#ifndef REPORT_H
#define REPORT_H

#include <stdint.h>

struct reading {
	int32_t temp;   /* 0.01 degC */
	uint32_t hum;   /* 0.01 %RH */
	uint32_t press; /* 0.1 Pa */
};

int report_init(void);
void report_send(const struct reading *r);

#endif
