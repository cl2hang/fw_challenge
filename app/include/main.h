/**
 * @file  main.h
 * @brief Declaration of all API functions.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#ifndef _FC_MAIN_H_
#define _FC_MAIN_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include "app_uuids.h"
#include "app_config.h"
#include <zephyr/kernel.h>
#include <zephyr/types.h>
#include <stddef.h>
#include <string.h>
#include <errno.h>
#include <zephyr/sys/printk.h>
#include <inttypes.h>
#include <stdint.h>
#include <zephyr/logging/log.h>


// system status
#define FC_SYSTEM_STATUS_IDLE 0
#define FC_SYSTEM_STATUS_SAMPLING 1
#define FC_SYSTEM_STATUS_ERROR 2


/* API functions */

// from status_led.c
int fc_led_init(void);
void fc_led_switch(int new_status);

// from adc_sample.c
int fc_adc_init(void);
void fc_adc_enable(bool enabled);
int32_t fc_adc_read(void);

// from ble.c
void fc_ble_start(void);
int fc_ble_write_voltage_mv(uint32_t mv);
void fc_ble_toggle_notif_enabled(void);

// from user_btn.c
typedef void (*fn_btn_callback)(void); // button event callback
int fc_btn_init(fn_btn_callback cb);

// from nvs_persist.c
int fc_nvs_init(void);
uint32_t fc_nvs_read_sample_count(void);
int fc_nvs_inc_sample_count(void);

// from watchdog.c
int fc_wdt_init(void);
void fc_wdt_start(void);
void fc_wdt_stop_feed(void);

//from app_util.c
void fc_util_encode(uint32_t v, uint8_t* buf);
uint32_t fc_util_decode(uint8_t* buf, int len);
bool fc_util_intv_range_check(uint32_t v);


#ifdef __cplusplus
}
#endif

#endif /* _FC_MAIN_H_ */