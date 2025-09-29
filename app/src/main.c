/**
 * @file  main.c
 * @brief My Fw Challenge project.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#include "main.h"
#include <zephyr/sys/reboot.h>

LOG_MODULE_REGISTER(fc_main);

// ADC sampling work items
static struct k_work_delayable adc_sample_work;

/*
 * @brief ADC sampling work.
 */
static void adc_sample_work_fn(struct k_work *item)
{
    // 1. stop watchdog, and schedule the next work
    k_work_schedule(&adc_sample_work, K_MSEC(FC_SAMPLE_INTERVAL_MS));

    // 2. Read ADC
    LOG_INF("Sampling...");
    fc_adc_enable(true);
    fc_led_switch(FC_SYSTEM_STATUS_SAMPLING);
    int32_t ret = fc_adc_read();
    fc_adc_enable(false);

    // 3. put system state to either IDLE or ERROR according to ADC reading
    // Error conditions:
    //   (1) ADC failure
    //   (2) fail to persist sample counter in NVS
    //   (3) fail to update the corresponding BLE character
    //   (4) voltage is below the threshold
    if (ret >= 0)
    {
        uint32_t mv = ret;
        printk("VDD: %d mV\n", mv);
        int err = fc_nvs_inc_sample_count();
#if FC_BLE_ENABLED
        err += fc_ble_write_voltage_mv(mv);
#endif
        if (err >= 0)
        {
            if (mv >= FC_VOLTAGE_THRESHOLD_MV)
            { // successful
                LOG_INF("Sampling sucessful. New sample count: %u\n", fc_nvs_read_sample_count());
                fc_led_switch(FC_SYSTEM_STATUS_IDLE);
                return;
            }
            else
            {
                LOG_ERR("Voltage below threshold!!!");
            }
        }
    }

    // error occurred!
    LOG_ERR("Error occurred during ADC sampling. Error: %d", ret);
    fc_led_switch(FC_SYSTEM_STATUS_ERROR);
}

/**
 * @brief User button click callback. Will toggle the BLE notification enabled state
 *        as a result.
 */
void on_btn_user_click(void)
{
    if (FC_BLE_ENABLED)
    {
        fc_ble_toggle_notif_enabled();
    }
}

/**
 * @brief Show welcome message and print out system configuration once system
 *        is launched successfully.
 */
void welcome_message(void)
{
    printk("\n\n********************************************************\n\n");
    printk("Welcom to FW Challenge!\n\n");
    printk("System configuration:\n");
    printk("\tSample interval: %u ms\n", FC_SAMPLE_INTERVAL_MS);
    printk("\tThreshold voltage: %u mV\n", FC_VOLTAGE_THRESHOLD_MV);
#if FC_BLE_ENABLED
    printk("\tBluetooth: enabled\n");
#else
    printk("\tBluetooth: disabled\n");
#endif
    printk("\tPrevious sample count: %u mV\n", fc_nvs_read_sample_count());
    printk("\n********************************************************\n\n");
}

int main(void)
{
    // 1. initialize sampling work and all components
    //    reboot if failed
    k_work_init_delayable(&adc_sample_work, adc_sample_work_fn);

    int err = fc_btn_init(on_btn_user_click);
    err += fc_nvs_init();
    err += fc_led_init();
    err += fc_adc_init();
    err += fc_wdt_init();

    if (err)
    {
        LOG_ERR("FW-CHALLENGE: initialization failed. Reboot!!!\r\n");
        sys_reboot(SYS_REBOOT_COLD);
        return -1;
    }

    // 2. show welcome message and print out configuration info
    welcome_message();

    // 3. start watchdog, start BLE advertising
    fc_wdt_start();
#if FC_BLE_ENABLED
    fc_ble_start();
#endif

    // 4. schedule the 1st sampling immediately after system is stablized
    k_work_schedule(&adc_sample_work, K_MSEC(5000));

    return 0;
}
