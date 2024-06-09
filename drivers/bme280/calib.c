#include "calib.h"

static uint16_t u16(const uint8_t *b)
{
	return (uint16_t)(b[0] | (b[1] << 8));
}

static int16_t s16(const uint8_t *b)
{
	return (int16_t)u16(b);
}

void calib_parse(struct calib *c, const uint8_t *tp, const uint8_t *h)
{
	c->t1 = u16(tp);
	c->t2 = s16(tp + 2);
	c->t3 = s16(tp + 4);

	c->p1 = u16(tp + 6);
	c->p2 = s16(tp + 8);
	c->p3 = s16(tp + 10);
	c->p4 = s16(tp + 12);
	c->p5 = s16(tp + 14);
	c->p6 = s16(tp + 16);
	c->p7 = s16(tp + 18);
	c->p8 = s16(tp + 20);
	c->p9 = s16(tp + 22);

	c->h1 = tp[25];
	c->h2 = s16(h);
	c->h3 = h[2];
	/* h4 and h5 are 12 bit signed and share the byte at 0xE5 */
	c->h4 = (int16_t)((int8_t)h[3] * 16 + (h[4] & 0x0f));
	c->h5 = (int16_t)((int8_t)h[5] * 16 + (h[4] >> 4));
	c->h6 = (int8_t)h[6];
}

int32_t calib_t_fine(const struct calib *c, int32_t raw)
{
	int32_t a = (raw >> 3) - ((int32_t)c->t1 << 1);
	int32_t b = (raw >> 4) - (int32_t)c->t1;

	return ((a * c->t2) >> 11) + ((((b * b) >> 12) * c->t3) >> 14);
}

int32_t calib_temp(int32_t t_fine)
{
	return (t_fine * 5 + 128) >> 8;
}

uint32_t calib_press(const struct calib *c, int32_t raw, int32_t t_fine)
{
	int64_t t = (int64_t)t_fine - 128000;
	int64_t off, scale, p;

	off = t * t * c->p6;
	off += t * c->p5 * 131072;
	off += (int64_t)c->p4 * 34359738368;

	scale = ((t * t * c->p3) >> 8) + t * c->p2 * 4096;
	scale = ((140737488355328 + scale) * c->p1) >> 33;
	if (scale == 0) {
		return 0;
	}

	p = 1048576 - raw;
	p = (p * 2147483648 - off) * 3125 / scale;
	off = (c->p9 * (p >> 13) * (p >> 13)) >> 25;
	off += (c->p8 * p) >> 19;

	return (uint32_t)(((p + off) >> 8) + c->p7 * 16);
}

uint32_t calib_hum(const struct calib *c, int32_t raw, int32_t t_fine)
{
	int32_t t = t_fine - 76800;
	int32_t x, gain, v;

	x = (raw * 16384 - c->h4 * 1048576 - c->h5 * t + 16384) >> 15;

	gain = (((t * c->h6) >> 10) * (((t * c->h3) >> 11) + 32768)) >> 10;
	gain = ((gain + 2097152) * c->h2 + 8192) >> 14;

	v = x * gain;
	v -= ((((v >> 15) * (v >> 15)) >> 7) * c->h1) >> 4;

	if (v < 0) {
		v = 0;
	} else if (v > 419430400) {
		v = 419430400;
	}

	return (uint32_t)(v >> 12);
}
