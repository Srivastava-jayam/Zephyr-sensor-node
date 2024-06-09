#ifndef CALIB_H
#define CALIB_H

#include <stdint.h>

#define CALIB_TP_LEN 26
#define CALIB_H_LEN  7

struct calib {
	uint16_t t1;
	int16_t t2, t3;
	uint16_t p1;
	int16_t p2, p3, p4, p5, p6, p7, p8, p9;
	uint8_t h1;
	int16_t h2;
	uint8_t h3;
	int16_t h4, h5;
	int8_t h6;
};

void calib_parse(struct calib *c, const uint8_t *tp, const uint8_t *h);

/* t_fine feeds the pressure and humidity corrections */
int32_t calib_t_fine(const struct calib *c, int32_t raw);

/* 0.01 degC */
int32_t calib_temp(int32_t t_fine);

/* Pa, 8 fractional bits */
uint32_t calib_press(const struct calib *c, int32_t raw, int32_t t_fine);

/* %RH, 10 fractional bits */
uint32_t calib_hum(const struct calib *c, int32_t raw, int32_t t_fine);

#endif
