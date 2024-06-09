#define DT_DRV_COMPAT bosch_bme280_oneshot

#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/byteorder.h>

#include "calib.h"

LOG_MODULE_REGISTER(bme280, CONFIG_SENSOR_LOG_LEVEL);

#define REG_CALIB_TP  0x88
#define REG_ID        0xD0
#define REG_RESET     0xE0
#define REG_CALIB_H   0xE1
#define REG_CTRL_HUM  0xF2
#define REG_STATUS    0xF3
#define REG_CTRL_MEAS 0xF4
#define REG_CONFIG    0xF5
#define REG_DATA      0xF7

#define CHIP_ID          0x60
#define RESET_CMD        0xB6
#define STATUS_MEASURING BIT(3)
#define STATUS_COPYING   BIT(0)

#define HUM_X1         0x01
#define TEMP_PRESS_X1  ((1 << 5) | (1 << 2))
#define MODE_FORCED    0x01

struct bme280_cfg {
	struct i2c_dt_spec i2c;
};

struct bme280_data {
	struct calib cal;
	int32_t temp;
	uint32_t press;
	uint32_t hum;
};

static int wait_clear(const struct i2c_dt_spec *i2c, uint8_t mask)
{
	uint8_t status;
	int err;

	for (int i = 0; i < 10; i++) {
		err = i2c_reg_read_byte_dt(i2c, REG_STATUS, &status);
		if (err) {
			return err;
		}
		if (!(status & mask)) {
			return 0;
		}
		k_msleep(1);
	}

	return -ETIMEDOUT;
}

static int bme280_fetch(const struct device *dev, enum sensor_channel chan)
{
	const struct bme280_cfg *cfg = dev->config;
	struct bme280_data *data = dev->data;
	uint8_t buf[8];
	int32_t t_fine;
	int err;

	if (chan != SENSOR_CHAN_ALL) {
		return -ENOTSUP;
	}

	err = i2c_reg_write_byte_dt(&cfg->i2c, REG_CTRL_MEAS, TEMP_PRESS_X1 | MODE_FORCED);
	if (err) {
		return err;
	}

	/* 9.3 ms worst case at x1 */
	k_msleep(10);
	err = wait_clear(&cfg->i2c, STATUS_MEASURING);
	if (err) {
		return err;
	}

	err = i2c_burst_read_dt(&cfg->i2c, REG_DATA, buf, sizeof(buf));
	if (err) {
		return err;
	}

	t_fine = calib_t_fine(&data->cal, sys_get_be24(&buf[3]) >> 4);
	data->temp = calib_temp(t_fine);
	data->press = calib_press(&data->cal, sys_get_be24(&buf[0]) >> 4, t_fine);
	data->hum = calib_hum(&data->cal, sys_get_be16(&buf[6]), t_fine);

	return 0;
}

static int bme280_get(const struct device *dev, enum sensor_channel chan,
		      struct sensor_value *val)
{
	const struct bme280_data *data = dev->data;

	switch (chan) {
	case SENSOR_CHAN_AMBIENT_TEMP:
		val->val1 = data->temp / 100;
		val->val2 = data->temp % 100 * 10000;
		return 0;
	case SENSOR_CHAN_PRESS:
		/* kPa */
		val->val1 = data->press / 256000;
		val->val2 = data->press % 256000 * 125 / 32;
		return 0;
	case SENSOR_CHAN_HUMIDITY:
		val->val1 = data->hum / 1024;
		val->val2 = data->hum % 1024 * 15625 / 16;
		return 0;
	default:
		return -ENOTSUP;
	}
}

static const struct sensor_driver_api bme280_api = {
	.sample_fetch = bme280_fetch,
	.channel_get = bme280_get,
};

static int bme280_init(const struct device *dev)
{
	const struct bme280_cfg *cfg = dev->config;
	struct bme280_data *data = dev->data;
	uint8_t tp[CALIB_TP_LEN], h[CALIB_H_LEN];
	uint8_t id;
	int err;

	if (!i2c_is_ready_dt(&cfg->i2c)) {
		LOG_ERR("i2c bus not ready");
		return -ENODEV;
	}

	err = i2c_reg_read_byte_dt(&cfg->i2c, REG_ID, &id);
	if (err) {
		LOG_ERR("no answer at 0x%02x (%d)", cfg->i2c.addr, err);
		return err;
	}
	if (id != CHIP_ID) {
		LOG_ERR("chip id 0x%02x, expected 0x%02x", id, CHIP_ID);
		return -ENODEV;
	}

	err = i2c_reg_write_byte_dt(&cfg->i2c, REG_RESET, RESET_CMD);
	if (err) {
		return err;
	}
	k_msleep(2);
	err = wait_clear(&cfg->i2c, STATUS_COPYING);
	if (err) {
		return err;
	}

	err = i2c_burst_read_dt(&cfg->i2c, REG_CALIB_TP, tp, sizeof(tp));
	if (err) {
		return err;
	}
	err = i2c_burst_read_dt(&cfg->i2c, REG_CALIB_H, h, sizeof(h));
	if (err) {
		return err;
	}
	calib_parse(&data->cal, tp, h);

	err = i2c_reg_write_byte_dt(&cfg->i2c, REG_CONFIG, 0);
	if (err) {
		return err;
	}

	/* latched by the next write to ctrl_meas */
	return i2c_reg_write_byte_dt(&cfg->i2c, REG_CTRL_HUM, HUM_X1);
}

#define BME280_DEFINE(n)                                                       \
	static struct bme280_data data_##n;                                    \
	static const struct bme280_cfg cfg_##n = {                             \
		.i2c = I2C_DT_SPEC_INST_GET(n),                                \
	};                                                                     \
	SENSOR_DEVICE_DT_INST_DEFINE(n, bme280_init, NULL, &data_##n, &cfg_##n, \
				     POST_KERNEL, CONFIG_SENSOR_INIT_PRIORITY, \
				     &bme280_api);

DT_INST_FOREACH_STATUS_OKAY(BME280_DEFINE)
