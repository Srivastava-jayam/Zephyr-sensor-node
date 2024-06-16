#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/ztest.h>

#include "fake_bme280.h"

static const struct device *const bme = DEVICE_DT_GET(DT_NODELABEL(bme280));
static const struct device *const bmp = DEVICE_DT_GET(DT_NODELABEL(bmp280));

static void before(void *f)
{
	fake_set_raw(519888, 415148, 30000);
	fake_set_stuck(false);
	fake_set_offline(false);
}

static void check(enum sensor_channel chan, int32_t val1, int32_t val2, int32_t tol)
{
	struct sensor_value v;

	zassert_ok(sensor_channel_get(bme, chan, &v));
	zassert_equal(v.val1, val1, "%d.%06d", v.val1, v.val2);
	zassert_within(v.val2, val2, tol, "%d.%06d", v.val1, v.val2);
}

ZTEST(driver, test_chip_id)
{
	zassert_true(device_is_ready(bme));
	zassert_false(device_is_ready(bmp));
}

ZTEST(driver, test_reading)
{
	zassert_ok(sensor_sample_fetch(bme));
	check(SENSOR_CHAN_AMBIENT_TEMP, 25, 80000, 0);
	check(SENSOR_CHAN_PRESS, 100, 653260, 100);
	check(SENSOR_CHAN_HUMIDITY, 56, 206000, 10000);
}

ZTEST(driver, test_below_zero)
{
	fake_set_raw(400000, 415148, 26000);
	zassert_ok(sensor_sample_fetch(bme));
	check(SENSOR_CHAN_AMBIENT_TEMP, -12, -640000, 0);
}

ZTEST(driver, test_one_conversion_per_fetch)
{
	int start = fake_conversions();

	for (int i = 1; i <= 3; i++) {
		zassert_ok(sensor_sample_fetch(bme));
		zassert_equal(fake_conversions(), start + i);
	}
}

ZTEST(driver, test_conversion_never_ends)
{
	fake_set_stuck(true);
	zassert_equal(sensor_sample_fetch(bme), -ETIMEDOUT);
}

ZTEST(driver, test_unplugged_and_back)
{
	fake_set_offline(true);
	zassert_equal(sensor_sample_fetch(bme), -EIO);

	fake_set_offline(false);
	zassert_ok(sensor_sample_fetch(bme));
	check(SENSOR_CHAN_AMBIENT_TEMP, 25, 80000, 0);
}

ZTEST(driver, test_unsupported_channel)
{
	struct sensor_value v;

	zassert_equal(sensor_channel_get(bme, SENSOR_CHAN_LIGHT, &v), -ENOTSUP);
	zassert_equal(sensor_sample_fetch_chan(bme, SENSOR_CHAN_PRESS), -ENOTSUP);
}

ZTEST_SUITE(driver, NULL, NULL, before, NULL, NULL);
