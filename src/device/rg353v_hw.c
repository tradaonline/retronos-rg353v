/* SPDX-License-Identifier: GPL-3.0-only */
/* Anbernic RG353V hardware facts for log pack report (src/hwreport.h). */
#include "hwfacts.h"

void plat_hw_facts(hw_facts *f)
{
	static char klog[1 << 18];
	char line[160];

	memset(f, 0, sizeof *f);
	f->closed_total = -1;
	snprintf(f->panel, sizeof f->panel, "built-in, 640x480");
	hwf_common(f);
	hwf_klog(klog, sizeof klog);
	if (hw_klog_line(klog, "nv3051d", line, sizeof line) ||
	    hw_klog_line(klog, "st7703", line, sizeof line) ||
	    hw_klog_line(klog, "dsi", line, sizeof line))
		snprintf(f->panel, sizeof f->panel, "built-in, 640x480: %.70s", line);
	if (hw_klog_line(klog, "panfrost", line, sizeof line))
		snprintf(f->gpu_kernel, sizeof f->gpu_kernel, "%s", line);
}
