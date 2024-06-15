#include <zephyr/ztest.h>

#include "calib.h"

static const uint8_t tp[CALIB_TP_LEN] = {
	0x70, 0x6b, 0x43, 0x67, 0x18, 0xfc, 0x7d, 0x8e, 0x43, 0xd6, 0xd0, 0x0b, 0x27,
	0x0b, 0x8c, 0x00, 0xf9, 0xff, 0x8c, 0x3c, 0xf8, 0xc6, 0x70, 0x17, 0x00, 0x4b,
};
static const uint8_t hum[CALIB_H_LEN] = {0x72, 0x01, 0x00, 0x13, 0x29, 0x03, 0x1e};

static struct calib cal;

static void before(void *f)
{
	calib_parse(&cal, tp, hum);
}

ZTEST(calib, test_parse)
{
	zassert_equal(cal.t1, 27504);
	zassert_equal(cal.t2, 26435);
	zassert_equal(cal.t3, -1000);
	zassert_equal(cal.p1, 36477);
	zassert_equal(cal.p2, -10685);
	zassert_equal(cal.p6, -7);
	zassert_equal(cal.p9, 6000);
	zassert_equal(cal.h1, 75);
	zassert_equal(cal.h2, 370);
	zassert_equal(cal.h3, 0);
	zassert_equal(cal.h4, 313);
	zassert_equal(cal.h5, 50);
	zassert_equal(cal.h6, 30);
}

ZTEST(calib, test_parse_negative_humidity)
{
	const uint8_t h[CALIB_H_LEN] = {0x72, 0x01, 0x00, 0xec, 0x5a, 0xfe, 0xe2};

	calib_parse(&cal, tp, h);
	zassert_equal(cal.h4, -310);
	zassert_equal(cal.h5, -27);
	zassert_equal(cal.h6, -30);
}

/* raw values and results from the worked example in the BMP280 datasheet */
ZTEST(calib, test_datasheet_example)
{
	int32_t t_fine = calib_t_fine(&cal, 519888);

	zassert_equal(t_fine, 128422);
	zassert_equal(calib_temp(t_fine), 2508);
	zassert_within(calib_press(&cal, 415148, t_fine), 25767236, 26);
}

ZTEST(calib, test_below_zero)
{
	int32_t t_fine = calib_t_fine(&cal, 400000);

	zassert_equal(calib_temp(t_fine), -1264);
	zassert_within(calib_press(&cal, 415148, t_fine), 24298573, 26);
	zassert_within(calib_hum(&cal, 26000, t_fine), 34490, 10);
}

ZTEST(calib, test_humidity)
{
	zassert_within(calib_hum(&cal, 30000, 128422), 57555, 10);
}

ZTEST(calib, test_humidity_limits)
{
	zassert_equal(calib_hum(&cal, 0, 128422), 0);
	zassert_equal(calib_hum(&cal, 65535, 128422), 100 * 1024);
}

ZTEST(calib, test_blank_calibration)
{
	struct calib blank = {0};

	zassert_equal(calib_press(&blank, 415148, 128422), 0);
}

ZTEST_SUITE(calib, NULL, NULL, before, NULL, NULL);
