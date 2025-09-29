/**
 * @file  watchdog.c
 * @brief Use watchdog to make sure the system is on guard.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#include "main.h"
#include <zephyr/device.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/sys/reboot.h>

LOG_MODULE_REGISTER(fc_wdt);

/* Watchdog device handle */
#define WDT_NODE DT_ALIAS(watchdog0)

/* When watchdog is supported */
#if DT_NODE_HAS_STATUS_OKAY(WDT_NODE)

#define FC_WDT_MIN_WINDOW_MS 0
#define FC_WDT_MAX_WINDOW_MS 2000U
#define FC_WDT_FEED_TIME_MS 500U

// watchdog channel ID
static int s_wdt_channel_id = -1;


const struct device *const wdt = DEVICE_DT_GET(WDT_NODE);

// the feeding timer
void wdt_feed_timer_fn(struct k_timer *timer);
K_TIMER_DEFINE(wdt_feed_timer, wdt_feed_timer_fn, NULL);

/**
 * @brief feed WDT once timer is expired.
 */
void wdt_feed_timer_fn(struct k_timer *timer)
{
    wdt_feed(wdt, s_wdt_channel_id);
}

/**
 * @brief initialization.
 */
int fc_wdt_init(void)
{

    if (!device_is_ready(wdt))
    {
        LOG_ERR("%s: device not ready.", wdt->name);
        return -ENODEV;
    }

    return 0;
}

/**
 * @brief start WDT.
 */
void fc_wdt_start(void)
{
    struct wdt_timeout_cfg wdt_config = {
        .flags = WDT_FLAG_RESET_SOC,
        .window.min = FC_WDT_MIN_WINDOW_MS,
        .window.max = FC_WDT_MAX_WINDOW_MS,
    };

    s_wdt_channel_id = wdt_install_timeout(wdt, &wdt_config);
    if (s_wdt_channel_id < 0)
    {
        LOG_ERR("Watchdog install error.");
        goto wtd_enable_err;
    }

    int err = wdt_setup(wdt, WDT_FLAG_RESET_SOC);
    if (err < 0)
    {
        LOG_ERR("Watchdog setup error.\n");
        goto wtd_enable_err;
    }

    k_timer_start(&wdt_feed_timer, K_MSEC(FC_WDT_FEED_TIME_MS), K_MSEC(FC_WDT_FEED_TIME_MS));
    return;

wtd_enable_err:
    sys_reboot(SYS_REBOOT_COLD);
}

/**
 * @brief stop feeding WDT. called when a critical error occurred and
 *         an immediately system reset is needed.
 */
void fc_wdt_stop_feed(void)
{
    k_timer_stop(&wdt_feed_timer);
}

#else

// in case wdt is not supported (e.g, in native_sim)
int fc_wdt_init(void){return 0;}
void fc_wdt_start(void){}
void fc_wdt_stop_feed(void){}

#endif /* #if DT_NODE_HAS_STATUS_OKAY(WDT_NODE) */
