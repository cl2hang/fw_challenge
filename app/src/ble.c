/**
 * @file  ble.c
 * @brief The BLE module, including a customized GATT service "fcs".
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#include "main.h"
#include <zephyr/sys/byteorder.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>

LOG_MODULE_REGISTER(fc_ble);

/* only build the content if "CONFIG_BT=y" */
#if CONFIG_BT

static uint32_t s_voltage_mv = 0;
static bool s_notify_enabled = true;

// advertising data
static const struct bt_data ad[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
	BT_DATA_BYTES(BT_DATA_UUID128_ALL, FC_UUID_FCS_VAL_ENCODE),
};

static const struct bt_data sd[] = {
	BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME, sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

// BLE advertising work
static struct k_work_delayable ble_adv_work;

/**
 * @brief ADC sampling work.
 */
static void ble_adv_work_fn(struct k_work *item)
{
	int err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
	if (err)
	{
		LOG_ERR("Advertising failed to start. Reboot to recover! Error: %d.", err);
		fc_wdt_stop_feed(); // stop feeding the watchdog
		return;
	}
	LOG_INF("Advertising successfully started.");
}

/**
 * @brief called once BLE is connected.
 */
static void connected_cb(struct bt_conn *conn, uint8_t err)
{
	if (err)
	{
		LOG_ERR("Connection failed, err 0x%02x %s.", err, bt_hci_err_to_str(err));
	}
	else
	{
		LOG_INF("Bluetooth connected!!");
	}
}

/**
 * @brief called when BLE is disconnected.
 */
static void disconnected_cb(struct bt_conn *conn, uint8_t reason)
{
	LOG_INF("Bluetooth disconnected, reason 0x%02x %s.", reason, bt_hci_err_to_str(reason));
}

/**
 * @brief BLE disconnect is complete.
 */
static void recycled_cb(void)
{
	LOG_INF("Previous conn object recycled. Disconnect is complete!\n");
	k_work_schedule(&ble_adv_work, K_NO_WAIT);
}

// BLE connection callback
BT_CONN_CB_DEFINE(conn_callbacks) = {
	.connected = connected_cb,
	.disconnected = disconnected_cb,
	.recycled = recycled_cb,
};

/**
 * @brief called when the voltage (mV) characteristc is read.
 */
static ssize_t read_voltage_mv(struct bt_conn *conn,
							   const struct bt_gatt_attr *attr, void *buf,
							   uint16_t len, uint16_t offset)
{
	fc_util_encode(s_voltage_mv, buf);
	return bt_gatt_attr_read(conn, attr, buf, len, offset, (void *)buf, 4);
}

/**
 * @brief called when the sample interval (ms) characteristc is read.
 */
static ssize_t read_sample_interval(struct bt_conn *conn,
									const struct bt_gatt_attr *attr, void *buf,
									uint16_t len, uint16_t offset)
{
	uint32_t intv = FC_SAMPLE_INTERVAL_MS;
	fc_util_encode(intv, buf);
	return bt_gatt_attr_read(conn, attr, buf, len, offset, buf, 4);
}

/**
 * @brief called when the user enables/disables the voltage characteristic notification.
 */
static void volt_mv_ccc_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
	s_notify_enabled = (value == BT_GATT_CCC_NOTIFY) ? 1 : 0;
	if (s_notify_enabled)
	{
		LOG_INF("Bluetooth notification enabled.");
	}
	else
	{
		LOG_INF("Bluetooth notification disabled.");
	}
}

/**
 * @brief
 * The custome Bluetooth Gatt service
 * Name: FCS, FW Challenge Service
 * Characteristics: voltage (mV), readable, notifyable.
 * Characteristics: sample interval (ms), readable.
 */
BT_GATT_SERVICE_DEFINE(fcs,
					   BT_GATT_PRIMARY_SERVICE(FC_UUID_FCS),
					   BT_GATT_CHARACTERISTIC(FC_UUID_VOLT_MV,
											  BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
											  BT_GATT_PERM_READ,
											  read_voltage_mv, NULL, NULL),
					   BT_GATT_CCC(volt_mv_ccc_changed,
								   BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
					   BT_GATT_CHARACTERISTIC(FC_UUID_INTV_MS,
											  BT_GATT_CHRC_READ,
											  BT_GATT_PERM_READ,
											  read_sample_interval, NULL, NULL), );

/**
 * @brief initialize and start Bluetooth.
 */
void fc_ble_start(void)
{

	k_work_init_delayable(&ble_adv_work, ble_adv_work_fn);

	int err = bt_enable(NULL);
	if (err)
	{
		LOG_ERR("Bluetooth init failed. Error: %d.", err);
		return;
	}

	LOG_INF("Bluetooth initialized.");
	k_work_schedule(&ble_adv_work, K_NO_WAIT);
}

/**
 * @brief update the VDD voltage (mV). Will notify if enabled.
 *
 * @param mv the new voltage value in mV
 *
 * @return 0 successful
 * @return <0 error occurred during BLE notification
 */
int fc_ble_write_voltage_mv(uint32_t mv)
{
	s_voltage_mv = mv;

	if (s_notify_enabled)
	{
		LOG_INF("Notifying ...");
		int rc = bt_gatt_notify(NULL, &fcs.attrs[1], &s_voltage_mv, sizeof(int));

		if (rc < 0 && rc != -ENOTCONN)
		{
			LOG_ERR("Bluetooth notification failed!");
		}

		return rc == -ENOTCONN ? 0 : rc;
	}

	return 0;
}

/**
 * @brief toggle local BLE notification enabled.
 */
void fc_ble_toggle_notif_enabled(void)
{
	s_notify_enabled = !s_notify_enabled;
	if (s_notify_enabled)
	{
		LOG_INF("Bluetooth notification enabled.");
	}
	else
	{
		LOG_INF("Bluetooth notification disabled.");
	}
}

#else
void fc_ble_start(void) {}
int fc_ble_write_voltage_mv(uint32_t mv) {return 0;}
void fc_ble_toggle_notif_enabled(void) {}
#endif /* CONFIG_BT */