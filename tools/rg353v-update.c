/* SPDX-License-Identifier: GPL-3.0-only */
/* Native on-device A/B Wi-Fi System Update client for Retronos on the
 * Anbernic RG353V, adapted from tools/rgsp-update.c and linked directly with
 * update/slots.c:
 *   zyperos-update <check|download|cancel|rollback|confirm|status>
 *                  [--card DIR] [--device NAME] [--channel stable|test]
 *                  [--source URL] [--system FILE] [--cacert FILE]
 *
 * Implements zyperos.elf's status/lock/latest-system.txt contract (src/main.c,
 * src/sysupdate.c, src/update_screen.c) using the RG353V's real A/B rootfs
 * slots (p2/p4 + p1:/{a,b}/{Image,rk3566-anbernic-rg353v-zyperos.dtb} +
 * p1:/bootstate.txt). */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <ctype.h>
#include <curl/curl.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <openssl/evp.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>

#include "update.h"

#define DEFAULT_STABLE_URL \
	"https://github.com/tradaonline/retronos-rg353v/releases/latest/download/retronos-rg353v-update.txt"
#define DEFAULT_TEST_URL \
	"https://github.com/tradaonline/retronos-rg353v/releases/latest/download/retronos-rg353v-test-update.txt"

#define MANIFEST_NAME_STABLE "retronos-rg353v-update.txt"
#define MANIFEST_NAME_TEST   "retronos-rg353v-test-update.txt"
#define KERNEL_FILE_NAME     "Image"
#define DTB_FILE_NAME        "rk3566-anbernic-rg353v-zyperos.dtb"

#ifndef ZYPEROS_VERSION
#define ZYPEROS_VERSION "1.1.1"
#endif

#define MIN_BATTERY_PCT    25
#define SPACE_MARGIN_BYTES (32ULL * 1024ULL * 1024ULL)
#define UP_PATH_BUF        1024
#define UP_DIR_BUF         512

typedef struct {
	char version[32];
	unsigned long long size;
	char sha256[65];
	char url[1024];
	unsigned long long kernel_size;
	char kernel_sha256[65];
	char kernel_url[1024];
	unsigned long long dtb_size;
	char dtb_sha256[65];
	char dtb_url[1024];
	char notes[16][256];
	int nnotes;
} manifest_t;

typedef struct {
	char *data;
	size_t len;
	size_t cap;
} mem_buf;

static struct {
	char card[UP_DIR_BUF];
	char device[64];
	char channel[16];
	char state_dir[UP_PATH_BUF - 256];
	char stage_dir[UP_PATH_BUF - 192];
	char root_dir[UP_PATH_BUF - 256];
	char system_file[UP_PATH_BUF - 128];
	char cacert_file[UP_PATH_BUF - 128];
	char installed[32];
	char source_override[768];
	int min_battery;
} g_cfg;

static bool g_slots;
static char g_slot_running;
static char g_slot_other_ver[32];
static bool g_none_published;

/* Used by update/slots.c (up_slot_write). */
void up_sha256_hex(const unsigned char d[32], char out[UP_SHA_HEX + 1])
{
	static const char hex[] = "0123456789abcdef";

	for (int i = 0; i < 32; i++) {
		out[i * 2] = hex[d[i] >> 4];
		out[i * 2 + 1] = hex[d[i] & 0x0f];
	}
	out[UP_SHA_HEX] = '\0';
}

static void copy_trunc(char *dst, size_t n, const char *src)
{
	if (!n) return;
	snprintf(dst, n, "%.*s", (int)(n - 1), src ? src : "");
}

static int mkdir_p(const char *path, mode_t mode)
{
	char tmp[UP_PATH_BUF];
	size_t len;

	copy_trunc(tmp, sizeof tmp, path);
	len = strlen(tmp);
	if (len == 0) return 0;
	if (tmp[len - 1] == '/') tmp[len - 1] = '\0';
	for (char *p = tmp + 1; *p; p++) {
		if (*p == '/') {
			*p = '\0';
			if (mkdir(tmp, mode) != 0 && errno != EEXIST) return -1;
			*p = '/';
		}
	}
	if (mkdir(tmp, mode) != 0 && errno != EEXIST) return -1;
	return 0;
}

static bool read_first_line(const char *path, char *buf, size_t n)
{
	FILE *f = fopen(path, "r");

	if (!f) { buf[0] = '\0'; return false; }
	if (!fgets(buf, (int)n, f)) buf[0] = '\0';
	fclose(f);
	buf[strcspn(buf, "\r\n")] = '\0';
	return buf[0] != '\0';
}

static bool read_system_version(const char *path, char *out, size_t n)
{
	FILE *f = fopen(path, "r");
	char line[256];
	bool found = false;

	out[0] = '\0';
	if (!f) return false;
	while (fgets(line, sizeof line, f)) {
		line[strcspn(line, "\r\n")] = '\0';
		if (strncmp(line, "version ", 8) == 0 && line[8]) {
			copy_trunc(out, n, line + 8);
			found = true;
			break;
		}
	}
	fclose(f);
	return found;
}

static int su_version_cmp(const char *a, const char *b)
{
	for (int i = 0; i < 3; i++) {
		char *ea, *eb;
		unsigned long x = strtoul(a, &ea, 10), y = strtoul(b, &eb, 10);
		if (x != y) return x < y ? -1 : 1;
		a = ea;
		b = eb;
		if (*a == '.') a++;
		if (*b == '.') b++;
	}
	if (*a == '-' && *b != '-') return -1;
	if (*b == '-' && *a != '-') return 1;
	if (*a != '-') return strcmp(a, b) < 0 ? -1 : strcmp(a, b) > 0;
	a++;
	b++;
	while (*a && *b) {
		size_t na = strcspn(a, "."), nb = strcspn(b, ".");
		int da = na && strspn(a, "0123456789") >= na;
		int db = nb && strspn(b, "0123456789") >= nb;

		if (da && db) {
			unsigned long x = strtoul(a, NULL, 10), y = strtoul(b, NULL, 10);
			if (x != y) return x < y ? -1 : 1;
		} else if (da != db) {
			return da ? -1 : 1;
		} else {
			int c = memcmp(a, b, na < nb ? na : nb);
			if (c) return c < 0 ? -1 : 1;
			if (na != nb) return na < nb ? -1 : 1;
		}
		a += na;
		b += nb;
		if (*a == '.') a++;
		if (*b == '.') b++;
	}
	return *a ? 1 : *b ? -1 : 0;
}

static void write_status(const char *state, const char *version,
                         unsigned long long download, unsigned long long done,
                         unsigned long long total, unsigned long long need,
                         const char *msg)
{
	char path[UP_PATH_BUF], tmp[UP_PATH_BUF];
	FILE *f;

	snprintf(path, sizeof path, "%s/status", g_cfg.state_dir);
	snprintf(tmp, sizeof tmp, "%s/status.tmp", g_cfg.state_dir);
	f = fopen(tmp, "w");
	if (!f) return;
	fprintf(f, "state %s\n", state);
	fprintf(f, "installed %s\n", g_cfg.installed);
	if (version && version[0]) fprintf(f, "version %s\n", version);
	fprintf(f, "kind system\n");
	if (download > 0) fprintf(f, "download %llu\n", download);
	if (done > 0)     fprintf(f, "done %llu\n", done);
	if (total > 0)    fprintf(f, "total %llu\n", total);
	if (need > 0)     fprintf(f, "need %llu\n", need);
	if (g_slots && g_slot_running)
		fprintf(f, "slot %c\n", g_slot_running);
	if (g_slots && g_slot_other_ver[0] && strcmp(g_slot_other_ver, "-") != 0)
		fprintf(f, "other %s\n", g_slot_other_ver);
	if (msg && msg[0]) fprintf(f, "message %s\n", msg);
	fprintf(f, "cancel yes\n");
	fprintf(f, "time %lld\n", (long long)time(NULL));
	fflush(f);
	fsync(fileno(f));
	fclose(f);
	rename(tmp, path);
}

static size_t mem_write_cb(void *ptr, size_t size, size_t nmemb, void *userdata)
{
	mem_buf *b = userdata;
	size_t n = size * nmemb;

	if (b->len + n + 1 > 4u * 1024u * 1024u) return 0;
	if (b->len + n + 1 > b->cap) {
		size_t ncap = b->cap ? b->cap * 2 : 8192;
		while (ncap < b->len + n + 1) ncap *= 2;
		char *p = realloc(b->data, ncap);
		if (!p) return 0;
		b->data = p;
		b->cap = ncap;
	}
	memcpy(b->data + b->len, ptr, n);
	b->len += n;
	b->data[b->len] = '\0';
	return n;
}

static void configure_curl_tls(CURL *curl)
{
	if (g_cfg.cacert_file[0] && access(g_cfg.cacert_file, R_OK) == 0) {
		curl_easy_setopt(curl, CURLOPT_CAINFO, g_cfg.cacert_file);
		return;
	}
	char cacert[UP_PATH_BUF];
	snprintf(cacert, sizeof cacert, "%s/cacert.pem", g_cfg.root_dir);
	if (access(cacert, R_OK) == 0)
		curl_easy_setopt(curl, CURLOPT_CAINFO, cacert);
}

static void resolve_manifest_url(char *out, size_t n)
{
	char src[768] = "";
	const char *mname = strcmp(g_cfg.channel, "test") == 0
	                  ? MANIFEST_NAME_TEST : MANIFEST_NAME_STABLE;

	if (g_cfg.source_override[0]) {
		copy_trunc(src, sizeof src, g_cfg.source_override);
	} else {
		char p[UP_PATH_BUF];
		snprintf(p, sizeof p, "%s/source", g_cfg.state_dir);
		read_first_line(p, src, sizeof src);
	}
	if (!src[0]) {
		copy_trunc(out, n,
		           strcmp(g_cfg.channel, "test") == 0 ? DEFAULT_TEST_URL : DEFAULT_STABLE_URL);
		return;
	}
	size_t l = strlen(src);
	if (l > 0 && src[l - 1] == '/')
		snprintf(out, n, "%s%s", src, mname);
	else if (l > 4 && strcmp(src + l - 4, ".txt") != 0)
		snprintf(out, n, "%s/%s", src, mname);
	else
		copy_trunc(out, n, src);
}

static void resolve_asset_url(const char *manifest_url, const char *raw, char *out, size_t n)
{
	if (strncmp(raw, "http://", 7) == 0 || strncmp(raw, "https://", 8) == 0 ||
	    strncmp(raw, "file://", 7) == 0) {
		copy_trunc(out, n, raw);
		return;
	}
	const char *slash = strrchr(manifest_url, '/');
	if (slash && n > 2) {
		int dirlen = (int)(slash - manifest_url);
		if (dirlen > (int)(n - 2)) dirlen = (int)(n - 2);
		if (dirlen < 0) dirlen = 0;
		snprintf(out, n, "%.*s/%.*s", dirlen, manifest_url,
		         (int)(n - (size_t)dirlen - 2), raw);
	} else {
		copy_trunc(out, n, raw);
	}
}

static bool valid_sha_hex(const char *s)
{
	if (strlen(s) != 64) return false;
	for (int i = 0; i < 64; i++)
		if (!isxdigit((unsigned char)s[i])) return false;
	return true;
}

static void lowercase_hex(char *s)
{
	for (int i = 0; s[i]; i++)
		s[i] = (char)tolower((unsigned char)s[i]);
}

static bool has_kernel(const manifest_t *m)
{
	return m->kernel_size > 0 && valid_sha_hex(m->kernel_sha256) && m->kernel_url[0];
}

static bool has_dtb(const manifest_t *m)
{
	return m->dtb_size > 0 && valid_sha_hex(m->dtb_sha256) && m->dtb_url[0];
}

static bool parse_manifest(const char *text, const char *manifest_url, manifest_t *m)
{
	char hdr[64] = "";
	const char *p = text;
	bool saw_hdr = false;

	memset(m, 0, sizeof *m);
	while (p && *p) {
		const char *e = strchr(p, '\n');
		size_t n = e ? (size_t)(e - p) : strlen(p);
		char line[1280];

		if (n >= sizeof line) n = sizeof line - 1;
		memcpy(line, p, n);
		line[n] = '\0';
		if (n > 0 && line[n - 1] == '\r') line[n - 1] = '\0';
		p = e ? e + 1 : NULL;

		if (!line[0] || line[0] == '#') continue;
		if (!saw_hdr) {
			copy_trunc(hdr, sizeof hdr, line);
			if (strcmp(hdr, "retronos-update 1") != 0) return false;
			saw_hdr = true;
			continue;
		}
		if (strncmp(line, "version ", 8) == 0) {
			copy_trunc(m->version, sizeof m->version, line + 8);
		} else if (strncmp(line, "size ", 5) == 0) {
			m->size = strtoull(line + 5, NULL, 10);
		} else if (strncmp(line, "sha256 ", 7) == 0) {
			copy_trunc(m->sha256, sizeof m->sha256, line + 7);
			lowercase_hex(m->sha256);
		} else if (strncmp(line, "url ", 4) == 0) {
			resolve_asset_url(manifest_url, line + 4, m->url, sizeof m->url);
		} else if (strncmp(line, "kernel_size ", 12) == 0) {
			m->kernel_size = strtoull(line + 12, NULL, 10);
		} else if (strncmp(line, "kernel_sha256 ", 14) == 0) {
			copy_trunc(m->kernel_sha256, sizeof m->kernel_sha256, line + 14);
			lowercase_hex(m->kernel_sha256);
		} else if (strncmp(line, "kernel_url ", 11) == 0) {
			resolve_asset_url(manifest_url, line + 11, m->kernel_url, sizeof m->kernel_url);
		} else if (strncmp(line, "dtb_size ", 9) == 0) {
			m->dtb_size = strtoull(line + 9, NULL, 10);
		} else if (strncmp(line, "dtb_sha256 ", 11) == 0) {
			copy_trunc(m->dtb_sha256, sizeof m->dtb_sha256, line + 11);
			lowercase_hex(m->dtb_sha256);
		} else if (strncmp(line, "dtb_url ", 8) == 0) {
			resolve_asset_url(manifest_url, line + 8, m->dtb_url, sizeof m->dtb_url);
		} else if (strncmp(line, "note ", 5) == 0 && m->nnotes < 16) {
			copy_trunc(m->notes[m->nnotes++], sizeof m->notes[0], line + 5);
		}
	}
	return saw_hdr && m->version[0] && m->size > 0 && valid_sha_hex(m->sha256) && m->url[0];
}

static bool write_latest_system(const manifest_t *m)
{
	char path[UP_PATH_BUF], tmp[UP_PATH_BUF];
	FILE *f;

	snprintf(path, sizeof path, "%s/latest-system.txt", g_cfg.state_dir);
	snprintf(tmp, sizeof tmp, "%s/latest-system.txt.tmp", g_cfg.state_dir);
	f = fopen(tmp, "w");
	if (!f) return false;
	fprintf(f, "#version %s\n#size %llu\n#sha256 %s\n#url %s\n",
	        m->version, m->size, m->sha256, m->url);
	if (has_kernel(m))
		fprintf(f, "#kernel_size %llu\n#kernel_sha256 %s\n#kernel_url %s\n",
		        m->kernel_size, m->kernel_sha256, m->kernel_url);
	if (has_dtb(m))
		fprintf(f, "#dtb_size %llu\n#dtb_sha256 %s\n#dtb_url %s\n",
		        m->dtb_size, m->dtb_sha256, m->dtb_url);
	for (int i = 0; i < m->nnotes; i++)
		fprintf(f, "note %s\n", m->notes[i]);
	fflush(f);
	fsync(fileno(f));
	fclose(f);
	return rename(tmp, path) == 0;
}

static bool load_cached_manifest(manifest_t *m)
{
	char path[UP_PATH_BUF], line[1280];
	FILE *f;

	memset(m, 0, sizeof *m);
	snprintf(path, sizeof path, "%s/latest-system.txt", g_cfg.state_dir);
	f = fopen(path, "r");
	if (!f) return false;
	while (fgets(line, sizeof line, f)) {
		line[strcspn(line, "\r\n")] = '\0';
		if (strncmp(line, "#version ", 9) == 0)
			copy_trunc(m->version, sizeof m->version, line + 9);
		else if (strncmp(line, "#size ", 6) == 0)
			m->size = strtoull(line + 6, NULL, 10);
		else if (strncmp(line, "#sha256 ", 8) == 0)
			copy_trunc(m->sha256, sizeof m->sha256, line + 8);
		else if (strncmp(line, "#url ", 5) == 0)
			copy_trunc(m->url, sizeof m->url, line + 5);
		else if (strncmp(line, "#kernel_size ", 13) == 0)
			m->kernel_size = strtoull(line + 13, NULL, 10);
		else if (strncmp(line, "#kernel_sha256 ", 15) == 0)
			copy_trunc(m->kernel_sha256, sizeof m->kernel_sha256, line + 15);
		else if (strncmp(line, "#kernel_url ", 12) == 0)
			copy_trunc(m->kernel_url, sizeof m->kernel_url, line + 12);
		else if (strncmp(line, "#dtb_size ", 10) == 0)
			m->dtb_size = strtoull(line + 10, NULL, 10);
		else if (strncmp(line, "#dtb_sha256 ", 12) == 0)
			copy_trunc(m->dtb_sha256, sizeof m->dtb_sha256, line + 12);
		else if (strncmp(line, "#dtb_url ", 9) == 0)
			copy_trunc(m->dtb_url, sizeof m->dtb_url, line + 9);
		else if (strncmp(line, "note ", 5) == 0 && m->nnotes < 16)
			copy_trunc(m->notes[m->nnotes++], sizeof m->notes[0], line + 5);
	}
	fclose(f);
	return m->version[0] && m->size > 0 && valid_sha_hex(m->sha256) && m->url[0];
}

static bool fetch_manifest(manifest_t *m, char *err, size_t errn)
{
	char url[1280], eb[CURL_ERROR_SIZE] = "";
	CURL *curl;
	CURLcode rc;
	long code = 0;
	mem_buf buf = {0};

	resolve_manifest_url(url, sizeof url);
	curl = curl_easy_init();
	if (!curl) {
		snprintf(err, errn, "curl init failed");
		return false;
	}
	curl_easy_setopt(curl, CURLOPT_URL, url);
	curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
	curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 20L);
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
	curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
	curl_easy_setopt(curl, CURLOPT_USERAGENT, "Retronos-RG353V-OTA/1.0");
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, mem_write_cb);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &buf);
	curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, eb);
	configure_curl_tls(curl);

	rc = curl_easy_perform(curl);
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
	curl_easy_cleanup(curl);

	g_none_published = rc == CURLE_OK && strncmp(url, "http", 4) == 0 && code == 404;

	if (rc != CURLE_OK || (strncmp(url, "http", 4) == 0 && code != 200)) {
		snprintf(err, errn, "fetch failed (%s, rc=%d, http %ld)",
		         eb[0] ? eb : curl_easy_strerror(rc), (int)rc, code);
		free(buf.data);
		return false;
	}
	if (!buf.data || !parse_manifest(buf.data, url, m)) {
		snprintf(err, errn, "invalid manifest");
		free(buf.data);
		return false;
	}
	free(buf.data);
	write_latest_system(m);
	return true;
}

static bool file_sha256_n(const char *path, unsigned long long exact_bytes, bool drop_cache,
                          char hex_out[65], char *err, size_t errn)
{
	int fd = open(path, O_RDONLY | O_CLOEXEC);
	unsigned char buf[65536], md[EVP_MAX_MD_SIZE];
	unsigned int md_len = 0;
	unsigned long long left = exact_bytes;
	EVP_MD_CTX *ctx;
	ssize_t n;

	if (fd < 0) {
		snprintf(err, errn, "cannot open %s", path);
		return false;
	}
#ifdef POSIX_FADV_DONTNEED
	if (drop_cache)
		posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED);
#endif
	ctx = EVP_MD_CTX_new();
	if (!ctx || EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) != 1) {
		if (ctx) EVP_MD_CTX_free(ctx);
		close(fd);
		snprintf(err, errn, "sha256 init failed");
		return false;
	}
	while (exact_bytes == 0 || left > 0) {
		size_t want = sizeof buf;
		if (exact_bytes > 0 && left < want) want = (size_t)left;
		n = read(fd, buf, want);
		if (n < 0) {
			if (errno == EINTR) continue;
			EVP_MD_CTX_free(ctx);
			close(fd);
			snprintf(err, errn, "read failed");
			return false;
		}
		if (n == 0) break;
		if (EVP_DigestUpdate(ctx, buf, (size_t)n) != 1) {
			EVP_MD_CTX_free(ctx);
			close(fd);
			snprintf(err, errn, "sha256 update failed");
			return false;
		}
		if (exact_bytes > 0) left -= (unsigned long long)n;
	}
	close(fd);
	if ((exact_bytes > 0 && left != 0) ||
	    EVP_DigestFinal_ex(ctx, md, &md_len) != 1 || md_len != 32) {
		EVP_MD_CTX_free(ctx);
		snprintf(err, errn, "sha256 read failed");
		return false;
	}
	EVP_MD_CTX_free(ctx);
	up_sha256_hex(md, hex_out);
	return true;
}

static bool boot_asset_matches(const char *boot, char slot, const char *name,
                               unsigned long long exp_size, const char *exp_sha)
{
	char p[UP_PATH_BUF], hex[65] = "", dummy[128] = "";
	struct stat st;

	snprintf(p, sizeof p, "%s/%c/%s", boot, slot, name);
	if (stat(p, &st) != 0 || (unsigned long long)st.st_size != exp_size)
		return false;
	if (!file_sha256_n(p, exp_size, false, hex, dummy, sizeof dummy))
		return false;
	return strcmp(hex, exp_sha) == 0;
}

static bool inspect_slots(const manifest_t *m, bool *pending_out,
                          bool *need_kernel_out, bool *need_dtb_out)
{
	char err[200];
	const char *boot;
	up_bootstate bs;
	char other = up_slot_other();

	if (pending_out) *pending_out = false;
	if (need_kernel_out) *need_kernel_out = m ? has_kernel(m) : false;
	if (need_dtb_out) *need_dtb_out = m ? has_dtb(m) : false;
	g_slot_other_ver[0] = '\0';

	if (!g_slots) return false;
	g_slot_running = up_slot_running();
	boot = up_boot_open(err, sizeof err);
	if (!boot) return false;

	if (up_bootstate_read(boot, &bs)) {
		const char *ov = up_bootstate_version(&bs, other);
		if (ov && strcmp(ov, "-") != 0)
			copy_trunc(g_slot_other_ver, sizeof g_slot_other_ver, ov);
		if (pending_out && m) {
			*pending_out = bs.slot[0] == other &&
			               strcmp(bs.trial, "1") == 0 &&
			               strcmp(up_bootstate_version(&bs, other), m->version) == 0;
		}
	}
	if (m) {
		if (need_kernel_out && has_kernel(m))
			*need_kernel_out = !boot_asset_matches(boot, g_slot_running, KERNEL_FILE_NAME,
			                                       m->kernel_size, m->kernel_sha256);
		if (need_dtb_out && has_dtb(m))
			*need_dtb_out = !boot_asset_matches(boot, g_slot_running, DTB_FILE_NAME,
			                                    m->dtb_size, m->dtb_sha256);
	}
	up_boot_close();
	return true;
}

static bool battery_ok(void)
{
	const char *skip = getenv("ZYPEROS_UPDATE_NO_BATTERY");
	DIR *d;
	struct dirent *de;
	char p[512], buf[32];
	int cap = -1, online = 0;

	if (skip && skip[0] && strcmp(skip, "0") != 0) return true;
	d = opendir("/sys/class/power_supply");
	if (!d) return true;
	while ((de = readdir(d)) != NULL) {
		if (de->d_name[0] == '.') continue;
		snprintf(p, sizeof p, "/sys/class/power_supply/%s/online", de->d_name);
		if (read_first_line(p, buf, sizeof buf) && atoi(buf) == 1) online = 1;
		snprintf(p, sizeof p, "/sys/class/power_supply/%s/capacity", de->d_name);
		if (read_first_line(p, buf, sizeof buf)) cap = atoi(buf);
	}
	closedir(d);
	return online || cap < 0 || cap >= g_cfg.min_battery;
}

typedef struct {
	const char *version;
	unsigned long long total_all;
	unsigned long long base_all;
	curl_off_t resume_off;
	long long last_ms;
} dl_prog_t;

static long long now_ms(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}

static int dl_progress_cb(void *clientp, curl_off_t dltotal, curl_off_t dlnow,
                          curl_off_t ultotal, curl_off_t ulnow)
{
	dl_prog_t *p = clientp;
	long long t = now_ms();
	unsigned long long done = p->base_all + (unsigned long long)(p->resume_off + dlnow);
	unsigned long long tot = p->total_all;

	(void)dltotal;
	(void)ultotal;
	(void)ulnow;
	if (done > tot && tot > 0) done = tot;
	if (t - p->last_ms >= 250) {
		p->last_ms = t;
		write_status("downloading", p->version, tot, done, tot, 0, "");
	}
	return 0;
}

static bool verify_asset_file(const char *path, unsigned long long exp_size, const char *exp_sha,
                              const void *magic, size_t magic_off, size_t magic_len,
                              const char *label, char *err, size_t errn)
{
	int fd = open(path, O_RDONLY | O_CLOEXEC);
	struct stat st;
	unsigned char mbuf[16];
	char hex[65];

	if (fd < 0 || fstat(fd, &st) != 0) {
		if (fd >= 0) close(fd);
		snprintf(err, errn, "cannot open staged %s", label);
		return false;
	}
	if ((unsigned long long)st.st_size != exp_size) {
		close(fd);
		snprintf(err, errn, "%s size mismatch (%llu != %llu)", label,
		         (unsigned long long)st.st_size, exp_size);
		return false;
	}
	if (magic_len > 0 && magic_len <= sizeof mbuf &&
	    (pread(fd, mbuf, magic_len, (off_t)magic_off) != (ssize_t)magic_len ||
	     memcmp(mbuf, magic, magic_len) != 0)) {
		close(fd);
		snprintf(err, errn, "invalid %s header", label);
		return false;
	}
	close(fd);
	if (!file_sha256_n(path, exp_size, true, hex, err, errn)) return false;
	if (strcmp(hex, exp_sha) != 0) {
		snprintf(err, errn, "%s sha256 mismatch", label);
		return false;
	}
	return true;
}

static bool download_to_part(const char *url, unsigned long long exp_size, const char *exp_sha,
                             const char *part_path, const char *part_meta, const char *version,
                             unsigned long long base_all, unsigned long long total_all,
                             bool *space_err, unsigned long long *space_need,
                             bool *stopped_err, unsigned long long *stopped_done,
                             char *err, size_t errn)
{
	struct statvfs vfs;
	struct stat st;
	curl_off_t resume_from = 0;
	char prev_sha[128] = "";
	char eb[CURL_ERROR_SIZE] = "";
	FILE *fp;
	CURL *curl;
	CURLcode rc;
	long code = 0;
	dl_prog_t prog;

	if (stat(part_path, &st) == 0 && read_first_line(part_meta, prev_sha, sizeof prev_sha) &&
	    strcmp(prev_sha, exp_sha) == 0 && (unsigned long long)st.st_size <= exp_size) {
		resume_from = (curl_off_t)st.st_size;
	} else {
		unlink(part_path);
		unlink(part_meta);
		fp = fopen(part_meta, "w");
		if (fp) {
			fprintf(fp, "%s\n", exp_sha);
			fclose(fp);
		}
	}

	if (statvfs(g_cfg.stage_dir, &vfs) == 0 || statvfs(g_cfg.card, &vfs) == 0) {
		unsigned long long free_b = (unsigned long long)vfs.f_bavail * vfs.f_frsize;
		unsigned long long remain = exp_size > (unsigned long long)resume_from
		                          ? exp_size - (unsigned long long)resume_from : 0;
		unsigned long long need = remain + SPACE_MARGIN_BYTES;
		if (free_b < need) {
			*space_err = true;
			*space_need = need;
			*stopped_done = base_all + (unsigned long long)resume_from;
			return false;
		}
	}

	if ((unsigned long long)resume_from >= exp_size)
		return true;

	fp = fopen(part_path, resume_from > 0 ? "ab" : "wb");
	if (!fp) {
		snprintf(err, errn, "cannot write .part");
		return false;
	}
	curl = curl_easy_init();
	if (!curl) {
		fclose(fp);
		snprintf(err, errn, "curl init failed");
		return false;
	}
	prog.version = version;
	prog.total_all = total_all;
	prog.base_all = base_all;
	prog.resume_off = resume_from;
	prog.last_ms = 0;

	write_status("downloading", version, total_all,
	             base_all + (unsigned long long)resume_from, total_all, 0, "");
	curl_easy_setopt(curl, CURLOPT_URL, url);
	curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
	curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 8L);
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 20L);
	curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 1024L);
	curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 30L);
	curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
	curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, eb);
	curl_easy_setopt(curl, CURLOPT_USERAGENT, "Retronos-RG353V-OTA/1.0");
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
	if (resume_from > 0) curl_easy_setopt(curl, CURLOPT_RESUME_FROM_LARGE, resume_from);
	curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
	curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, dl_progress_cb);
	curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &prog);
	configure_curl_tls(curl);

	rc = curl_easy_perform(curl);
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
	curl_easy_cleanup(curl);
	fflush(fp);
	fsync(fileno(fp));
	fclose(fp);

	bool http_ok = (strncmp(url, "http", 4) != 0) || code == 200 || code == 206;
	if (rc != CURLE_OK || !http_ok) {
		unsigned long long got = 0;
		if (stat(part_path, &st) == 0) got = (unsigned long long)st.st_size;
		snprintf(err, errn, "download stopped (%s, rc=%d, http %ld)",
		         eb[0] ? eb : curl_easy_strerror(rc), (int)rc, code);
		*stopped_err = true;
		*stopped_done = base_all + got;
		return false;
	}
	return true;
}

static bool fetch_and_verify_stage(const char *url, unsigned long long exp_size, const char *exp_sha,
                                   const char *stem, const void *magic, size_t magic_off,
                                   size_t magic_len, const char *label, const char *version,
                                   unsigned long long base_all, unsigned long long total_all,
                                   char *out_path, size_t out_n, char *err, size_t errn)
{
	char part_path[UP_PATH_BUF], part_meta[UP_PATH_BUF];
	bool space_err = false, stopped_err = false;
	unsigned long long need = 0, sdone = 0;

	snprintf(part_path, sizeof part_path, "%s/%s.part", g_cfg.stage_dir, stem);
	snprintf(part_meta, sizeof part_meta, "%s/%s.part.meta", g_cfg.stage_dir, stem);
	snprintf(out_path, out_n, "%s/%s", g_cfg.stage_dir, stem);

	if (access(out_path, F_OK) == 0 &&
	    verify_asset_file(out_path, exp_size, exp_sha, magic, magic_off, magic_len,
	                      label, err, errn)) {
		return true;
	}
	unlink(out_path);

	if (!download_to_part(url, exp_size, exp_sha, part_path, part_meta, version,
	                      base_all, total_all, &space_err, &need,
	                      &stopped_err, &sdone, err, errn)) {
		if (space_err)
			write_status("space", version, total_all, sdone, total_all, need, "");
		else if (stopped_err)
			write_status("stopped", version, total_all, sdone, total_all, 0, err);
		else
			write_status("error", version, total_all, 0, total_all, 0, err);
		return false;
	}

	write_status("verifying", version, total_all, base_all + exp_size, total_all, 0, "");
	if (!verify_asset_file(part_path, exp_size, exp_sha, magic, magic_off, magic_len,
	                       label, err, errn)) {
		unlink(part_path);
		unlink(part_meta);
		write_status("error", version, total_all, 0, total_all, 0, err);
		return false;
	}
	if (rename(part_path, out_path) != 0) {
		snprintf(err, errn, "cannot rename staged %s", label);
		write_status("error", version, total_all, 0, total_all, 0, err);
		return false;
	}
	unlink(part_meta);
	return true;
}

static bool install_boot_file(const char *src, const char *boot, char slot,
                              const char *name, const char *exp_sha,
                              char *err, size_t errn)
{
	char dir[UP_PATH_BUF - 128], dst[UP_PATH_BUF], tmp[UP_PATH_BUF + 8];
	char want_sha[65] = "", got_sha[65] = "";
	unsigned char buf[65536];
	struct stat st;
	unsigned long long size = 0;
	int in = -1, out = -1;
	ssize_t r;

	if (stat(src, &st) != 0) {
		snprintf(err, errn, "missing %s", name);
		return false;
	}
	size = (unsigned long long)st.st_size;
	if (exp_sha && exp_sha[0]) {
		copy_trunc(want_sha, sizeof want_sha, exp_sha);
	} else if (!file_sha256_n(src, size, false, want_sha, err, errn)) {
		return false;
	}

	if (snprintf(dir, sizeof dir, "%s/%c", boot, slot) >= (int)sizeof dir ||
	    mkdir_p(dir, 0755) != 0) {
		snprintf(err, errn, "cannot create boot slot %c dir", slot);
		return false;
	}
	if (snprintf(dst, sizeof dst, "%s/%s", dir, name) >= (int)sizeof dst ||
	    snprintf(tmp, sizeof tmp, "%s.new", dst) >= (int)sizeof tmp) {
		snprintf(err, errn, "boot path too long for %s", name);
		return false;
	}

	in = open(src, O_RDONLY | O_CLOEXEC);
	if (in < 0) {
		snprintf(err, errn, "cannot open %s", name);
		return false;
	}
	out = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
	if (out < 0) {
		close(in);
		snprintf(err, errn, "cannot write %s: %s", name, strerror(errno));
		return false;
	}
	while ((r = read(in, buf, sizeof buf)) > 0) {
		size_t off = 0;
		while (off < (size_t)r) {
			ssize_t w = write(out, buf + off, (size_t)r - off);
			if (w < 0) {
				if (errno == EINTR) continue;
				close(in);
				close(out);
				unlink(tmp);
				snprintf(err, errn, "writing %s failed: %s", name, strerror(errno));
				return false;
			}
			off += (size_t)w;
		}
	}
	close(in);
	if (r < 0 || fsync(out) != 0 || close(out) != 0) {
		unlink(tmp);
		snprintf(err, errn, "syncing %s failed", name);
		return false;
	}
	if (rename(tmp, dst) != 0) {
		unlink(tmp);
		snprintf(err, errn, "replacing %s failed", name);
		return false;
	}
	sync();
	if (!file_sha256_n(dst, size, true, got_sha, err, errn) ||
	    strcmp(got_sha, want_sha) != 0) {
		snprintf(err, errn, "%s readback sha256 mismatch", name);
		return false;
	}
	return true;
}

static const char *g_prog_version;
static unsigned long long g_prog_total;

static void install_tick(uint64_t done, uint64_t total)
{
	static long long last_ms;
	long long t = now_ms();

	if (done < total && t - last_ms < 250) return;
	last_ms = t;
	write_status("installing", g_prog_version, g_prog_total, done, total, 0, "");
}

static void remove_staged(void)
{
	static const char *const files[] = {
		"rootfs.squashfs", "rootfs.squashfs.part", "rootfs.squashfs.part.meta",
		KERNEL_FILE_NAME, KERNEL_FILE_NAME ".part", KERNEL_FILE_NAME ".part.meta",
		DTB_FILE_NAME, DTB_FILE_NAME ".part", DTB_FILE_NAME ".part.meta",
	};
	char p[UP_PATH_BUF];

	for (size_t i = 0; i < sizeof files / sizeof files[0]; i++) {
		snprintf(p, sizeof p, "%s/%s", g_cfg.stage_dir, files[i]);
		unlink(p);
	}
	rmdir(g_cfg.stage_dir);
	sync();
}

static unsigned long long calc_download_bytes(const manifest_t *m, bool need_kernel, bool need_dtb)
{
	unsigned long long tot = m->size;

	if (need_kernel) tot += m->kernel_size;
	if (need_dtb) tot += m->dtb_size;
	return tot;
}

static int cmd_check(void)
{
	manifest_t m;
	char err[160] = "";
	bool pending = false, need_kernel = false, need_dtb = false;
	unsigned long long total_sz;
	uint64_t cap = 0;

	inspect_slots(NULL, NULL, NULL, NULL);
	write_status("checking", "", 0, 0, 0, 0, "");
	if (!fetch_manifest(&m, err, sizeof err)) {
		if (g_none_published) {
			write_status("uptodate", g_cfg.installed, 0, 0, 0, 0, "no release published yet");
			return 0;
		}
		fprintf(stderr, "zyperos-update: check failed: %s\n", err);
		write_status("error", "", 0, 0, 0, 0, err);
		return 1;
	}
	if (su_version_cmp(m.version, g_cfg.installed) <= 0) {
		write_status("uptodate", g_cfg.installed, 0, 0, 0, 0, "");
		return 0;
	}
	if (g_slots && up_slot_size(up_slot_other(), &cap) && cap > 0 && m.size > cap) {
		write_status("too-big", m.version, m.size, 0, (unsigned long long)cap, 0,
		             "system image larger than slot");
		return 0;
	}
	inspect_slots(&m, &pending, &need_kernel, &need_dtb);
	if (pending) {
		total_sz = calc_download_bytes(&m, need_kernel, need_dtb);
		write_status("ready", m.version, total_sz, total_sz, total_sz, 0, "");
		return 0;
	}
	total_sz = calc_download_bytes(&m, need_kernel, need_dtb);
	write_status("available", m.version, total_sz, 0, total_sz, 0, "");
	return 0;
}

static int cmd_download(void)
{
	manifest_t m;
	char err[200] = "";
	char rootfs_path[UP_PATH_BUF], kernel_path[UP_PATH_BUF] = "", dtb_path[UP_PATH_BUF] = "";
	char src_boot[UP_PATH_BUF];
	bool pending = false, need_kernel = false, need_dtb = false;
	unsigned long long total_sz, done_base = 0;
	uint64_t cap = 0;
	const char *boot;
	up_bootstate bs;
	char running, other;
	static const unsigned char dtb_magic[4] = { 0xd0, 0x0d, 0xfe, 0xed };
	static const unsigned char arm64_magic[4] = { 'A', 'R', 'M', 0x64 };

	if (!g_slots) {
		write_status("unsupported", "", 0, 0, 0, 0, "A/B slots not active");
		return 2;
	}
	if (!load_cached_manifest(&m) && !fetch_manifest(&m, err, sizeof err)) {
		fprintf(stderr, "zyperos-update: download failed: %s\n", err);
		write_status("error", "", 0, 0, 0, 0, err[0] ? err : "manifest missing");
		return 1;
	}
	if (su_version_cmp(m.version, g_cfg.installed) <= 0) {
		write_status("uptodate", g_cfg.installed, 0, 0, 0, 0, "");
		return 0;
	}
	running = up_slot_running();
	other = up_slot_other();
	if (up_slot_size(other, &cap) && cap > 0 && m.size > cap) {
		write_status("too-big", m.version, m.size, 0, (unsigned long long)cap, 0,
		             "system image larger than slot");
		return 2;
	}
	inspect_slots(&m, &pending, &need_kernel, &need_dtb);
	total_sz = calc_download_bytes(&m, need_kernel, need_dtb);
	if (pending) {
		write_status("ready", m.version, total_sz, total_sz, total_sz, 0, "");
		return 0;
	}
	if (!battery_ok()) {
		write_status("battery", m.version, total_sz, 0, total_sz, 0, "");
		return 1;
	}
	if (mkdir_p(g_cfg.stage_dir, 0755) != 0) {
		write_status("error", m.version, total_sz, 0, total_sz, 0, "cannot create stage dir");
		return 1;
	}

	if (need_kernel) {
		if (!fetch_and_verify_stage(m.kernel_url, m.kernel_size, m.kernel_sha256,
		                            KERNEL_FILE_NAME, arm64_magic, 0x38, 4, "kernel",
		                            m.version, done_base, total_sz,
		                            kernel_path, sizeof kernel_path, err, sizeof err))
			return 1;
		done_base += m.kernel_size;
	}
	if (need_dtb) {
		if (!fetch_and_verify_stage(m.dtb_url, m.dtb_size, m.dtb_sha256,
		                            DTB_FILE_NAME, dtb_magic, 0, 4, "dtb",
		                            m.version, done_base, total_sz,
		                            dtb_path, sizeof dtb_path, err, sizeof err))
			return 1;
		done_base += m.dtb_size;
	}
	if (!fetch_and_verify_stage(m.url, m.size, m.sha256,
	                            "rootfs.squashfs", "hsqs", 0, 4, "squashfs",
	                            m.version, done_base, total_sz,
	                            rootfs_path, sizeof rootfs_path, err, sizeof err))
		return 1;

	write_status("installing", m.version, total_sz, 0, m.size * 2, 0, "");
	boot = up_boot_open(err, sizeof err);
	if (!boot) {
		fprintf(stderr, "zyperos-update: %s\n", err);
		write_status("error", m.version, total_sz, 0, total_sz, 0, err);
		return 1;
	}

	if (need_kernel) {
		if (!install_boot_file(kernel_path, boot, other, KERNEL_FILE_NAME,
		                       m.kernel_sha256, err, sizeof err)) {
			up_boot_close();
			fprintf(stderr, "zyperos-update: %s\n", err);
			write_status("error", m.version, total_sz, 0, total_sz, 0, err);
			return 1;
		}
	} else {
		snprintf(src_boot, sizeof src_boot, "%s/%c/%s", boot, running, KERNEL_FILE_NAME);
		if (!install_boot_file(src_boot, boot, other, KERNEL_FILE_NAME, NULL, err, sizeof err)) {
			up_boot_close();
			fprintf(stderr, "zyperos-update: %s\n", err);
			write_status("error", m.version, total_sz, 0, total_sz, 0, err);
			return 1;
		}
	}
	if (need_dtb) {
		if (!install_boot_file(dtb_path, boot, other, DTB_FILE_NAME,
		                       m.dtb_sha256, err, sizeof err)) {
			up_boot_close();
			fprintf(stderr, "zyperos-update: %s\n", err);
			write_status("error", m.version, total_sz, 0, total_sz, 0, err);
			return 1;
		}
	} else {
		snprintf(src_boot, sizeof src_boot, "%s/%c/%s", boot, running, DTB_FILE_NAME);
		if (!install_boot_file(src_boot, boot, other, DTB_FILE_NAME, NULL, err, sizeof err)) {
			up_boot_close();
			fprintf(stderr, "zyperos-update: %s\n", err);
			write_status("error", m.version, total_sz, 0, total_sz, 0, err);
			return 1;
		}
	}

	g_prog_version = m.version;
	g_prog_total = total_sz;
	if (!up_slot_write(rootfs_path, up_slot_part(other), m.size, m.sha256,
	                   install_tick, err, sizeof err)) {
		up_boot_close();
		fprintf(stderr, "zyperos-update: %s\n", err);
		write_status("error", m.version, total_sz, 0, total_sz, 0, err);
		return 1;
	}

	up_bootstate_read(boot, &bs);
	snprintf(bs.slot, sizeof bs.slot, "%c", other);
	strcpy(bs.trial, "1");
	strcpy(bs.try_, "0");
	strcpy(bs.fell, "-");
	up_bootstate_set_version(&bs, other, m.version);
	const char *cur = up_bootstate_version(&bs, running);
	if (!cur || !cur[0] || strcmp(cur, "-") == 0)
		up_bootstate_set_version(&bs, running, g_cfg.installed);
	if (!up_bootstate_write(boot, &bs)) {
		up_boot_close();
		write_status("error", m.version, total_sz, 0, total_sz, 0, "cannot write bootstate.txt");
		return 1;
	}
	up_boot_close();
	copy_trunc(g_slot_other_ver, sizeof g_slot_other_ver, m.version);
	remove_staged();
	sync();
	write_status("ready", m.version, total_sz, total_sz, total_sz, 0, "");
	return 0;
}

static void write_result(const char *fmt, const char *a, const char *b)
{
	char p[UP_PATH_BUF];
	FILE *f;

	snprintf(p, sizeof p, "%s/result", g_cfg.state_dir);
	f = fopen(p, "w");
	if (!f) return;
	if (b) fprintf(f, fmt, a, b);
	else fprintf(f, fmt, a);
	fflush(f);
	fsync(fileno(f));
	fclose(f);
}

static int cmd_confirm(void)
{
	char err[200], p[UP_PATH_BUF];
	const char *boot;
	up_bootstate bs;
	bool changed = false;
	char running, other;

	if (!g_slots) return 1;
	running = up_slot_running();
	other = up_slot_other();
	boot = up_boot_open(err, sizeof err);
	if (!boot) {
		fprintf(stderr, "zyperos-update: confirm: %s\n", err);
		return 2;
	}
	if (up_bootstate_read(boot, &bs)) {
		if (strcmp(bs.trial, "1") == 0 && bs.slot[0] == running) {
			const char *prev_v = up_bootstate_version(&bs, other);
			const char *cur_v = up_bootstate_version(&bs, running);
			strcpy(bs.trial, "0");
			strcpy(bs.try_, "0");
			changed = true;
			if (prev_v && prev_v[0] && strcmp(prev_v, "-") != 0)
				write_result("updated %s %s\n", prev_v, cur_v);
		}
		if (strcmp(bs.fell, "-") != 0) {
			char fell_slot = bs.fell[0];
			write_result("failed %s\n", up_bootstate_version(&bs, fell_slot), NULL);
			up_bootstate_set_version(&bs, fell_slot, "-");
			strcpy(bs.fell, "-");
			changed = true;
		}
		if (changed) up_bootstate_write(boot, &bs);
	}
	up_boot_close();
	if (changed) {
		snprintf(p, sizeof p, "%s/status", g_cfg.state_dir);
		unlink(p);
	}
	return 0;
}

static int cmd_rollback(void)
{
	char err[200], p[UP_PATH_BUF], prev[32];
	const char *boot, *ver;
	up_bootstate bs;
	char other;

	if (!g_slots) {
		write_status("unsupported", "", 0, 0, 0, 0, "A/B slots not active");
		return 2;
	}
	other = up_slot_other();
	boot = up_boot_open(err, sizeof err);
	if (!boot) {
		write_status("error", "", 0, 0, 0, 0, err);
		return 2;
	}
	if (!up_bootstate_read(boot, &bs)) {
		up_boot_close();
		write_status("error", "", 0, 0, 0, 0, "cannot read bootstate.txt");
		return 2;
	}
	ver = up_bootstate_version(&bs, other);
	if (!ver || !ver[0] || strcmp(ver, "-") == 0) {
		up_boot_close();
		write_status("error", "", 0, 0, 0, 0, "no system in other slot");
		return 1;
	}
	snprintf(bs.slot, sizeof bs.slot, "%c", other);
	strcpy(bs.trial, "0");
	strcpy(bs.try_, "0");
	if (!up_bootstate_write(boot, &bs)) {
		up_boot_close();
		write_status("error", "", 0, 0, 0, 0, "cannot write bootstate.txt");
		return 2;
	}
	up_boot_close();
	copy_trunc(g_slot_other_ver, sizeof g_slot_other_ver, ver);
	snprintf(p, sizeof p, "%s/ZyperOS.prev/VERSION", g_cfg.card);
	if (read_first_line(p, prev, sizeof prev) && strcmp(prev, ver) == 0) {
		FILE *f;
		snprintf(p, sizeof p, "%s/rollback", g_cfg.state_dir);
		if ((f = fopen(p, "w"))) {
			fprintf(f, "%s\n", prev);
			fflush(f);
			fsync(fileno(f));
			fclose(f);
		}
	}
	sync();
	write_status("rollback", ver, 0, 0, 0, 0, "");
	return 0;
}

static int cmd_cancel(void)
{
	manifest_t m;
	bool need_kernel = false, need_dtb = false;
	char err[200];

	remove_staged();
	if (g_slots) {
		const char *boot = up_boot_open(err, sizeof err);
		if (boot) {
			up_bootstate bs;
			char running = up_slot_running();
			char other = up_slot_other();
			if (up_bootstate_read(boot, &bs) &&
			    bs.slot[0] == other && strcmp(bs.trial, "1") == 0) {
				snprintf(bs.slot, sizeof bs.slot, "%c", running);
				strcpy(bs.trial, "0");
				strcpy(bs.try_, "0");
				up_bootstate_write(boot, &bs);
			}
			up_boot_close();
		}
	}
	if (!load_cached_manifest(&m)) {
		write_status("idle", "", 0, 0, 0, 0, "");
		return 0;
	}
	if (su_version_cmp(m.version, g_cfg.installed) <= 0) {
		write_status("uptodate", g_cfg.installed, 0, 0, 0, 0, "");
		return 0;
	}
	inspect_slots(&m, NULL, &need_kernel, &need_dtb);
	unsigned long long total_sz = calc_download_bytes(&m, need_kernel, need_dtb);
	write_status("available", m.version, total_sz, 0, total_sz, 0, "");
	return 0;
}

static void pid_write(bool on)
{
	char p[UP_PATH_BUF];
	FILE *f;

	snprintf(p, sizeof p, "%s/pid", g_cfg.state_dir);
	if (!on) { unlink(p); return; }
	if ((f = fopen(p, "w"))) {
		fprintf(f, "%ld\n", (long)getpid());
		fclose(f);
	}
}

static bool stop_running(void)
{
	char p[UP_PATH_BUF], line[64], self[PATH_MAX], other[PATH_MAX];
	long pid;
	ssize_t n;

	snprintf(p, sizeof p, "%s/pid", g_cfg.state_dir);
	if (!read_first_line(p, line, sizeof line) || (pid = strtol(line, NULL, 10)) <= 1 || pid == getpid())
		return false;
	n = readlink("/proc/self/exe", self, sizeof self - 1);
	if (n <= 0) return false;
	self[n] = 0;
	snprintf(p, sizeof p, "/proc/%ld/exe", pid);
	n = readlink(p, other, sizeof other - 1);
	if (n <= 0) return false;
	other[n] = 0;
	if (strcmp(self, other) != 0) return false;
	return kill((pid_t)pid, SIGTERM) == 0;
}

int main(int argc, char **argv)
{
	const char *cmd = argc > 1 ? argv[1] : NULL;
	const char *env_sys = getenv("ZYPEROS_UPDATE_SYSTEM");
	char lock_path[UP_PATH_BUF], ver_path[UP_PATH_BUF];
	int lock_fd = -1, rc = 0;

	if (!cmd || cmd[0] == '-') {
		fprintf(stderr, "usage: zyperos-update check|download|cancel|rollback|confirm|status "
		                "[--card DIR] [--device NAME] [--channel stable|test] [--source URL]\n");
		return 2;
	}

	copy_trunc(g_cfg.card, sizeof g_cfg.card, "/mnt/SDCARD");
	copy_trunc(g_cfg.device, sizeof g_cfg.device, "rg353v");
	copy_trunc(g_cfg.channel, sizeof g_cfg.channel, "stable");
	copy_trunc(g_cfg.system_file, sizeof g_cfg.system_file,
	           env_sys && env_sys[0] ? env_sys : "/etc/zyperos/system");
	g_cfg.min_battery = MIN_BATTERY_PCT;

	for (int i = 2; i < argc; i++) {
		if (!strcmp(argv[i], "--card") && i + 1 < argc)
			copy_trunc(g_cfg.card, sizeof g_cfg.card, argv[++i]);
		else if (!strcmp(argv[i], "--device") && i + 1 < argc)
			copy_trunc(g_cfg.device, sizeof g_cfg.device, argv[++i]);
		else if (!strcmp(argv[i], "--channel") && i + 1 < argc)
			copy_trunc(g_cfg.channel, sizeof g_cfg.channel, argv[++i]);
		else if (!strcmp(argv[i], "--source") && i + 1 < argc)
			copy_trunc(g_cfg.source_override, sizeof g_cfg.source_override, argv[++i]);
		else if (!strcmp(argv[i], "--system") && i + 1 < argc)
			copy_trunc(g_cfg.system_file, sizeof g_cfg.system_file, argv[++i]);
		else if (!strcmp(argv[i], "--cacert") && i + 1 < argc)
			copy_trunc(g_cfg.cacert_file, sizeof g_cfg.cacert_file, argv[++i]);
		else if (!strcmp(argv[i], "--min-battery") && i + 1 < argc)
			g_cfg.min_battery = atoi(argv[++i]);
		else if ((!strcmp(argv[i], "--keys") || !strcmp(argv[i], "--releases")) && i + 1 < argc)
			i++;
	}

	snprintf(g_cfg.state_dir, sizeof g_cfg.state_dir,
	         "%s/.userdata/%s/update", g_cfg.card, g_cfg.device);
	snprintf(g_cfg.stage_dir, sizeof g_cfg.stage_dir, "%s/stage", g_cfg.state_dir);
	snprintf(g_cfg.root_dir, sizeof g_cfg.root_dir, "%s/ZyperOS", g_cfg.card);
	if (!read_system_version(g_cfg.system_file, g_cfg.installed, sizeof g_cfg.installed)) {
		snprintf(ver_path, sizeof ver_path, "%s/VERSION", g_cfg.root_dir);
		if (!read_first_line(ver_path, g_cfg.installed, sizeof g_cfg.installed))
			copy_trunc(g_cfg.installed, sizeof g_cfg.installed, ZYPEROS_VERSION);
	}

	if (!strcmp(cmd, "status")) {
		char sp[UP_PATH_BUF], buf[1024];
		FILE *f;
		snprintf(sp, sizeof sp, "%s/status", g_cfg.state_dir);
		f = fopen(sp, "r");
		if (!f) {
			puts("state idle");
			return 0;
		}
		size_t r = fread(buf, 1, sizeof buf - 1, f);
		buf[r] = '\0';
		fclose(f);
		fputs(buf, stdout);
		return 0;
	}

	if (mkdir_p(g_cfg.state_dir, 0755) != 0) return 2;
	snprintf(lock_path, sizeof lock_path, "%s/lock", g_cfg.state_dir);
	lock_fd = open(lock_path, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
	if (lock_fd < 0) return 3;
	if (flock(lock_fd, LOCK_EX | LOCK_NB) != 0) {
		if (strcmp(cmd, "cancel") != 0 || !stop_running() || flock(lock_fd, LOCK_EX) != 0) {
			close(lock_fd);
			return 3;
		}
	}
	pid_write(true);

	g_slots = up_slots_init();
	if (g_slots) g_slot_running = up_slot_running();

	if (!strcmp(cmd, "confirm")) {
		rc = cmd_confirm();
	} else if (!strcmp(cmd, "rollback")) {
		rc = cmd_rollback();
	} else {
		curl_global_init(CURL_GLOBAL_DEFAULT);
		if (!strcmp(cmd, "check")) rc = cmd_check();
		else if (!strcmp(cmd, "download")) rc = cmd_download();
		else if (!strcmp(cmd, "cancel")) rc = cmd_cancel();
		else rc = 2;
		curl_global_cleanup();
	}

	pid_write(false);
	close(lock_fd);
	return rc;
}
