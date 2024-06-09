#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/sys/byteorder.h>

#include "report.h"

static uint16_t temp_le;
static uint16_t hum_le;
static uint32_t press_le;

static ssize_t read_u16(struct bt_conn *conn, const struct bt_gatt_attr *attr,
			void *buf, uint16_t len, uint16_t offset)
{
	return bt_gatt_attr_read(conn, attr, buf, len, offset, attr->user_data,
				 sizeof(uint16_t));
}

static ssize_t read_u32(struct bt_conn *conn, const struct bt_gatt_attr *attr,
			void *buf, uint16_t len, uint16_t offset)
{
	return bt_gatt_attr_read(conn, attr, buf, len, offset, attr->user_data,
				 sizeof(uint32_t));
}

BT_GATT_SERVICE_DEFINE(ess,
	BT_GATT_PRIMARY_SERVICE(BT_UUID_ESS),
	BT_GATT_CHARACTERISTIC(BT_UUID_TEMPERATURE, BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
			       BT_GATT_PERM_READ, read_u16, NULL, &temp_le),
	BT_GATT_CCC(NULL, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
	BT_GATT_CHARACTERISTIC(BT_UUID_HUMIDITY, BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
			       BT_GATT_PERM_READ, read_u16, NULL, &hum_le),
	BT_GATT_CCC(NULL, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
	BT_GATT_CHARACTERISTIC(BT_UUID_PRESSURE, BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
			       BT_GATT_PERM_READ, read_u32, NULL, &press_le),
	BT_GATT_CCC(NULL, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
);

static const struct bt_data ad[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR),
	BT_DATA_BYTES(BT_DATA_UUID16_ALL, BT_UUID_16_ENCODE(BT_UUID_ESS_VAL)),
};

static const struct bt_data sd[] = {
	BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME, sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

int report_init(void)
{
	int err;

	err = bt_enable(NULL);
	if (err) {
		return err;
	}

	return bt_le_adv_start(BT_LE_ADV_PARAM(BT_LE_ADV_OPT_CONNECTABLE,
					       BT_GAP_ADV_SLOW_INT_MIN,
					       BT_GAP_ADV_SLOW_INT_MAX, NULL),
			       ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
}

void report_send(const struct reading *r)
{
	temp_le = sys_cpu_to_le16((int16_t)r->temp);
	hum_le = sys_cpu_to_le16(r->hum);
	press_le = sys_cpu_to_le32(r->press);

	/* fails harmlessly when nobody is subscribed */
	bt_gatt_notify_uuid(NULL, BT_UUID_TEMPERATURE, ess.attrs, &temp_le, sizeof(temp_le));
	bt_gatt_notify_uuid(NULL, BT_UUID_HUMIDITY, ess.attrs, &hum_le, sizeof(hum_le));
	bt_gatt_notify_uuid(NULL, BT_UUID_PRESSURE, ess.attrs, &press_le, sizeof(press_le));
}
