#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "report.h"

LOG_MODULE_REGISTER(node, LOG_LEVEL_INF);

static const struct device *const bme = DEVICE_DT_GET(DT_NODELABEL(bme280));

K_MSGQ_DEFINE(readings, sizeof(struct reading), 4, 4);
K_TIMER_DEFINE(sample_timer, NULL, NULL);

static int take_reading(struct reading *r)
{
	struct sensor_value t, h, p;
	int err;

	err = sensor_sample_fetch(bme);
	if (err) {
		return err;
	}

	sensor_channel_get(bme, SENSOR_CHAN_AMBIENT_TEMP, &t);
	sensor_channel_get(bme, SENSOR_CHAN_HUMIDITY, &h);
	sensor_channel_get(bme, SENSOR_CHAN_PRESS, &p);

	r->temp = t.val1 * 100 + t.val2 / 10000;
	r->hum = h.val1 * 100 + h.val2 / 10000;
	r->press = p.val1 * 10000 + p.val2 / 100;

	return 0;
}

static void sample_loop(void *a, void *b, void *c)
{
	struct reading r;
	int err;

	k_timer_start(&sample_timer, K_NO_WAIT, K_SECONDS(CONFIG_SAMPLE_PERIOD_S));

	while (1) {
		k_timer_status_sync(&sample_timer);

		err = take_reading(&r);
		if (err) {
			LOG_ERR("read failed (%d)", err);
			continue;
		}
		if (k_msgq_put(&readings, &r, K_NO_WAIT)) {
			LOG_WRN("queue full");
		}
	}
}

static void report_loop(void *a, void *b, void *c)
{
	struct reading r;

	while (1) {
		k_msgq_get(&readings, &r, K_FOREVER);
		report_send(&r);
	}
}

K_THREAD_DEFINE(sampler, 1024, sample_loop, NULL, NULL, NULL, 5, 0, SYS_FOREVER_MS);
K_THREAD_DEFINE(reporter, 2048, report_loop, NULL, NULL, NULL, 7, 0, SYS_FOREVER_MS);

int main(void)
{
	int err;

	if (!device_is_ready(bme)) {
		LOG_ERR("bme280 not ready");
		return 0;
	}

	err = report_init();
	if (err) {
		LOG_ERR("report init failed (%d)", err);
		return 0;
	}

	k_thread_start(reporter);
	k_thread_start(sampler);

	return 0;
}
