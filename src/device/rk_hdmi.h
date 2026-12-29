/* SPDX-License-Identifier: GPL-3.0-only */
/* Event-driven DRM HDMI hotplug monitor for Rockchip RK3566.
 * Reads /sys/class/drm/card0-HDMI-<n>/status once on init and re-reads only
 * when NETLINK_KOBJECT_UEVENT reports a DRM/HDMI hotplug event. */
#ifndef ZYPEROS_RK_HDMI_H
#define ZYPEROS_RK_HDMI_H

#include <stdbool.h>
#include <string.h>

#ifdef __linux__

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/netlink.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

typedef struct {
	int  cached;
	int  nl_fd;
	bool nl_tried;
} rk_hdmi_mon;

#define RK_HDMI_MON_INIT { -1, -1, false }

static inline bool rk_hdmi_connected(void)
{
	DIR *d = opendir("/sys/class/drm");
	struct dirent *de;

	if (!d) return false;
	while ((de = readdir(d))) {
		char path[320], buf[32] = "";
		int fd;
		ssize_t n;

		if (strncmp(de->d_name, "card0-HDMI-", 11) != 0) continue;
		snprintf(path, sizeof path, "/sys/class/drm/%s/status", de->d_name);
		fd = open(path, O_RDONLY | O_CLOEXEC);
		if (fd < 0) continue;
		n = read(fd, buf, sizeof buf - 1);
		close(fd);
		if (n > 0 && strncmp(buf, "connected", 9) == 0) {
			closedir(d);
			return true;
		}
	}
	closedir(d);
	return false;
}

static inline int rk_hdmi_nl_fd(const rk_hdmi_mon *m) { return m->nl_fd; }

static inline int rk_hdmi_poll(rk_hdmi_mon *m)
{
	if (m->cached < 0)
		m->cached = rk_hdmi_connected() ? 1 : 0;
	if (!m->nl_tried) {
		struct sockaddr_nl sa;
		int fd;

		m->nl_tried = true;
		memset(&sa, 0, sizeof sa);
		sa.nl_family = AF_NETLINK;
		sa.nl_groups = 1;
		fd = socket(AF_NETLINK, SOCK_RAW | SOCK_NONBLOCK | SOCK_CLOEXEC, NETLINK_KOBJECT_UEVENT);
		if (fd >= 0 && bind(fd, (struct sockaddr *)&sa, sizeof sa) < 0) {
			close(fd);
			fd = -1;
		}
		m->nl_fd = fd;
	}
	if (m->nl_fd >= 0) {
		bool dirty = false;
		char buf[1024];

		for (;;) {
			ssize_t n = recv(m->nl_fd, buf, sizeof buf - 1, MSG_DONTWAIT);
			ssize_t off = 0;

			if (n < 0) {
				if (errno == ENOBUFS) {
					dirty = true;
					continue;
				}
				break;
			}
			buf[n] = '\0';
			while (off < n) {
				size_t len = strnlen(buf + off, (size_t)(n - off));
				if (strstr(buf + off, "SUBSYSTEM=drm") ||
				    strstr(buf + off, "HOTPLUG=1") ||
				    strstr(buf + off, "card0-HDMI"))
					dirty = true;
				off += (ssize_t)len + 1;
			}
		}
		if (dirty) m->cached = rk_hdmi_connected() ? 1 : 0;
	}
	return m->cached;
}

static inline void rk_hdmi_close(rk_hdmi_mon *m)
{
	if (m->nl_fd >= 0) {
		close(m->nl_fd);
		m->nl_fd = -1;
	}
	m->nl_tried = false;
	m->cached = -1;
}

#endif /* __linux__ */

#endif /* ZYPEROS_RK_HDMI_H */
