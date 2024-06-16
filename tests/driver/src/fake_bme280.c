#define DT_DRV_COMPAT bosch_bme280_oneshot

#include <errno.h>
#include <string.h>
#include <zephyr/device.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/i2c_emul.h>
#include <zephyr/sys/byteorder.h>

#include "fake_bme280.h"

struct fake_cfg {
	uint8_t id;
};

struct fake_data {
	uint8_t reg[256];
	uint8_t ptr;
	int copying;
	int measuring;
};

static const uint8_t calib_tp[] = {
	0x70, 0x6b, 0x43, 0x67, 0x18, 0xfc, 0x7d, 0x8e, 0x43, 0xd6, 0xd0, 0x0b, 0x27,
	0x0b, 0x8c, 0x00, 0xf9, 0xff, 0x8c, 0x3c, 0xf8, 0xc6, 0x70, 0x17, 0x00, 0x4b,
};
static const uint8_t calib_h[] = {0x72, 0x01, 0x00, 0x13, 0x29, 0x03, 0x1e};

static uint32_t raw_temp = 519888;
static uint32_t raw_press = 415148;
static uint16_t raw_hum = 30000;
static bool stuck;
static bool offline;
static int conversions;

void fake_set_raw(uint32_t temp, uint32_t press, uint16_t hum)
{
	raw_temp = temp;
	raw_press = press;
	raw_hum = hum;
}

void fake_set_stuck(bool on)
{
	stuck = on;
}

void fake_set_offline(bool on)
{
	offline = on;
}

int fake_conversions(void)
{
	return conversions;
}

static void put_result(struct fake_data *d, uint32_t temp, uint32_t press, uint16_t hum)
{
	sys_put_be24(press << 4, &d->reg[0xf7]);
	sys_put_be24(temp << 4, &d->reg[0xfa]);
	sys_put_be16(hum, &d->reg[0xfd]);
}

static void reset(struct fake_data *d)
{
	d->reg[0xf2] = 0;
	d->reg[0xf4] = 0;
	d->reg[0xf5] = 0;
	put_result(d, 0x80000, 0x80000, 0x8000);
	d->copying = 2;
	d->measuring = 0;
}

static void write_reg(struct fake_data *d, uint8_t reg, uint8_t val)
{
	if (reg == 0xe0) {
		if (val == 0xb6) {
			reset(d);
		}
		return;
	}

	d->reg[reg] = val;

	if (reg == 0xf4 && ((val & 3) == 1 || (val & 3) == 2)) {
		conversions++;
		d->measuring = 2;
		put_result(d, val >> 5 ? raw_temp : 0x80000,
			   (val >> 2) & 7 ? raw_press : 0x80000,
			   d->reg[0xf2] & 7 ? raw_hum : 0x8000);
		d->reg[0xf4] &= ~3;
	}
}

static uint8_t read_reg(struct fake_data *d, uint8_t reg)
{
	uint8_t status = 0;
	bool calib = (reg >= 0x88 && reg <= 0xa1) || (reg >= 0xe1 && reg <= 0xe7);

	if (reg == 0xf3) {
		if (d->copying) {
			d->copying--;
			status |= BIT(0);
		}
		if (stuck || d->measuring) {
			d->measuring -= d->measuring ? 1 : 0;
			status |= BIT(3);
		}
		return status;
	}

	if ((calib && d->copying) || (reg >= 0xf7 && d->measuring)) {
		return 0xff;
	}

	return d->reg[reg];
}

static int fake_transfer(const struct emul *target, struct i2c_msg *msgs, int num, int addr)
{
	struct fake_data *d = target->data;

	if (offline) {
		return -EIO;
	}

	for (int i = 0; i < num; i++) {
		if (msgs[i].flags & I2C_MSG_READ) {
			for (uint32_t n = 0; n < msgs[i].len; n++) {
				msgs[i].buf[n] = read_reg(d, d->ptr++);
			}
			continue;
		}
		d->ptr = msgs[i].buf[0];
		if (msgs[i].len == 2) {
			write_reg(d, d->ptr, msgs[i].buf[1]);
		}
	}

	return 0;
}

static int fake_init(const struct emul *target, const struct device *parent)
{
	const struct fake_cfg *cfg = target->cfg;
	struct fake_data *d = target->data;

	d->reg[0xd0] = cfg->id;
	memcpy(&d->reg[0x88], calib_tp, sizeof(calib_tp));
	memcpy(&d->reg[0xe1], calib_h, sizeof(calib_h));
	reset(d);

	return 0;
}

static struct i2c_emul_api fake_api = {
	.transfer = fake_transfer,
};

/* the part at 0x77 answers with the BMP280 id */
#define FAKE_DEFINE(n)                                                         \
	static struct fake_data fake_data_##n;                                 \
	static const struct fake_cfg fake_cfg_##n = {                          \
		.id = DT_INST_REG_ADDR(n) == 0x77 ? 0x58 : 0x60,               \
	};                                                                     \
	EMUL_DT_INST_DEFINE(n, fake_init, &fake_data_##n, &fake_cfg_##n,       \
			    &fake_api, NULL);

DT_INST_FOREACH_STATUS_OKAY(FAKE_DEFINE)
