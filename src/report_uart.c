#include <stdlib.h>
#include <zephyr/sys/printk.h>

#include "report.h"

int report_init(void)
{
	return 0;
}

void report_send(const struct reading *r)
{
	int t = abs(r->temp);

	printk("%s%d.%02d C  %u.%02u %%RH  %u.%02u hPa\n",
	       r->temp < 0 ? "-" : "", t / 100, t % 100,
	       r->hum / 100, r->hum % 100,
	       r->press / 1000, r->press % 1000 / 10);
}
