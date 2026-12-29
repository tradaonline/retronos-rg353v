#!/bin/sh
# Host unit test for tools/rg353v-update.c + update/slots.c.
set -eu

TMP=$(mktemp -d "${TMPDIR:-/tmp}/rg353v-update-check.XXXXXX")
HTTP_PID=
cleanup() {
	[ -n "$HTTP_PID" ] && kill "$HTTP_PID" 2>/dev/null || true
	rm -rf "$TMP"
}
trap cleanup EXIT

BIN="$TMP/zyperos-update"
cc -O2 -Wall -Wextra -Werror -Wno-unused-parameter -std=gnu11 -D_GNU_SOURCE \
	-DZYPEROS_VERSION='"1.1.1"' -Isrc -Iupdate \
	-o "$BIN" tools/rg353v-update.c update/slots.c -lcurl -lcrypto

CARD="$TMP/card"
BOOT="$TMP/boot"
SRV="$TMP/srv"
mkdir -p "$CARD/ZyperOS" "$BOOT/a" "$SRV"
printf '1.1.1\n' > "$CARD/ZyperOS/VERSION"
printf 'slot=a\ntrial=0\ntry=0\nfell=-\na=1.1.1\nb=-\n' > "$BOOT/bootstate.txt"

dd if=/dev/zero of="$TMP/part2" bs=1M count=1 2>/dev/null
dd if=/dev/zero of="$TMP/part4" bs=1M count=1 2>/dev/null
printf 'zyperos.slot=a zyperos.trial=0\n' > "$TMP/cmdline"
cat > "$TMP/system" <<'EOF'
version 1.1.1
update 1
device rg353v
table mbr
part-boot 1
part-root-a 2
part-root-b 4
part-games 3
EOF

# Fake squashfs ("hsqs" magic at offset 0)
python3 - "$SRV/rootfs.squashfs" <<'PY'
import sys
data = b"hsqs" + b"\x01\x02\x03\x04" * 4096
open(sys.argv[1], "wb").write(data)
PY

# Fake ARM64 Image ("ARM\x64" magic at offset 0x38)
python3 - "$SRV/Image" "$BOOT/a/Image" <<'PY'
import sys
new_img = b"\x00" * 0x38 + b"ARM\x64" + b"NEWK" * 1024
old_img = b"\x00" * 0x38 + b"ARM\x64" + b"OLDK" * 1024
open(sys.argv[1], "wb").write(new_img)
open(sys.argv[2], "wb").write(old_img)
PY

# Fake DTB (0xd00dfeed magic at offset 0)
python3 - "$SRV/rk3566-anbernic-rg353v-zyperos.dtb" "$BOOT/a/rk3566-anbernic-rg353v-zyperos.dtb" <<'PY'
import sys
new_dtb = b"\xd0\x0d\xfe\xed" + b"NEWD" * 256
old_dtb = b"\xd0\x0d\xfe\xed" + b"OLDD" * 256
open(sys.argv[1], "wb").write(new_dtb)
open(sys.argv[2], "wb").write(old_dtb)
PY

PORT=$(python3 -c 'import socket; s=socket.socket(); s.bind(("127.0.0.1",0)); print(s.getsockname()[1]); s.close()')
python3 -m http.server "$PORT" --bind 127.0.0.1 --directory "$SRV" >/dev/null 2>&1 &
HTTP_PID=$!
sleep 0.3

BASE="http://127.0.0.1:$PORT"
STATUS="$CARD/.userdata/rg353v/update/status"
LATEST="$CARD/.userdata/rg353v/update/latest-system.txt"
RESULT="$CARD/.userdata/rg353v/update/result"

export ZYPEROS_UPDATE_CMDLINE="$TMP/cmdline"
export ZYPEROS_UPDATE_BOOT="$BOOT"
export ZYPEROS_UPDATE_PART2="$TMP/part2"
export ZYPEROS_UPDATE_PART4="$TMP/part4"
export ZYPEROS_UPDATE_SYSTEM="$TMP/system"
export ZYPEROS_UPDATE_NO_BATTERY=1

# Test 1: 404 manifest -> uptodate with message
"$BIN" check --card "$CARD" --device rg353v --channel stable --source "$BASE/"
grep -qx 'state uptodate' "$STATUS"
grep -qx 'message no release published yet' "$STATUS"
echo "PASS 1: 404 -> uptodate"

# Write manifest for Tests 2-6
RFS_SZ=$(stat -c %s "$SRV/rootfs.squashfs")
RFS_SHA=$(sha256sum "$SRV/rootfs.squashfs" | awk '{print $1}')
KRN_SZ=$(stat -c %s "$SRV/Image")
KRN_SHA=$(sha256sum "$SRV/Image" | awk '{print $1}')
DTB_SZ=$(stat -c %s "$SRV/rk3566-anbernic-rg353v-zyperos.dtb")
DTB_SHA=$(sha256sum "$SRV/rk3566-anbernic-rg353v-zyperos.dtb" | awk '{print $1}')

cat > "$SRV/retronos-rg353v-update.txt" <<EOF
retronos-update 1
version 1.1.2
size $RFS_SZ
sha256 $RFS_SHA
url rootfs.squashfs
kernel_size $KRN_SZ
kernel_sha256 $KRN_SHA
kernel_url Image
dtb_size $DTB_SZ
dtb_sha256 $DTB_SHA
dtb_url rk3566-anbernic-rg353v-zyperos.dtb
note System Update: Fixed OTA endpoint for RG353V.
note A/B Slots: Verified kernel, DTB, and SquashFS flashing.
EOF

# Test 2: valid manifest -> available
"$BIN" check --card "$CARD" --device rg353v --channel stable --source "$BASE/"
grep -qx 'state available' "$STATUS"
grep -qx 'version 1.1.2' "$STATUS"
grep -qx 'slot a' "$STATUS"
grep -q '^note System Update:' "$LATEST"
grep -q '^note A/B Slots:' "$LATEST"
echo "PASS 2: valid manifest -> available"

# Test 3: download -> flashes part4, boot/b/{Image,dtb}, sets bootstate slot=b trial=1
"$BIN" download --card "$CARD" --device rg353v --channel stable --source "$BASE/"
grep -qx 'state ready' "$STATUS"
PART4_SHA=$(head -c "$RFS_SZ" "$TMP/part4" | sha256sum | awk '{print $1}')
[ "$PART4_SHA" = "$RFS_SHA" ]
[ "$(sha256sum "$BOOT/b/Image" | awk '{print $1}')" = "$KRN_SHA" ]
[ "$(sha256sum "$BOOT/b/rk3566-anbernic-rg353v-zyperos.dtb" | awk '{print $1}')" = "$DTB_SHA" ]
grep -qx 'slot=b' "$BOOT/bootstate.txt"
grep -qx 'trial=1' "$BOOT/bootstate.txt"
grep -qx 'try=0' "$BOOT/bootstate.txt"
grep -qx 'a=1.1.1' "$BOOT/bootstate.txt"
grep -qx 'b=1.1.2' "$BOOT/bootstate.txt"
echo "PASS 3: download -> flashed slot B + bootstate trial=1"

# Test 4: cancel -> reverts bootstate to slot=a trial=0, status available
"$BIN" cancel --card "$CARD" --device rg353v --channel stable --source "$BASE/"
grep -qx 'slot=a' "$BOOT/bootstate.txt"
grep -qx 'trial=0' "$BOOT/bootstate.txt"
grep -qx 'state available' "$STATUS"
echo "PASS 4: cancel -> reverted bootstate to slot A"

# Test 5: download again, simulate boot into slot b, confirm
"$BIN" download --card "$CARD" --device rg353v --channel stable --source "$BASE/"
grep -qx 'state ready' "$STATUS"
printf 'zyperos.slot=b zyperos.trial=1\n' > "$TMP/cmdline"
sed -i 's/^version 1.1.1$/version 1.1.2/' "$TMP/system"
"$BIN" confirm --card "$CARD" --device rg353v
grep -qx 'trial=0' "$BOOT/bootstate.txt"
grep -qx 'try=0' "$BOOT/bootstate.txt"
[ ! -e "$STATUS" ]
grep -qx 'updated 1.1.1 1.1.2' "$RESULT"
echo "PASS 5: confirm -> cleared trial and wrote result"

# Test 6: rollback from slot b -> slot=a trial=0
"$BIN" rollback --card "$CARD" --device rg353v
grep -qx 'slot=a' "$BOOT/bootstate.txt"
grep -qx 'trial=0' "$BOOT/bootstate.txt"
grep -qx 'state rollback' "$STATUS"
grep -qx 'version 1.1.1' "$STATUS"
echo "PASS 6: rollback -> switched back to slot A"

echo "ALL 6 RG353V OTA CHECKS PASSED"
