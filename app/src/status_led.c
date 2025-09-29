/**
 * @file  status_led.c
 * @brief Blinks a PWM LED with a different pattern depending on system state.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#include "main.h"
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>

LOG_MODULE_REGISTER(fc_led);

/* PWM LED device handle */
#define PWM_LED_NODE DT_ALIAS(led_status)

/* When PWM is supported */
#if DT_NODE_HAS_STATUS_OKAY(PWM_LED_NODE)

/* ideally, we want slow pattern period as 2s and fast period as 100ms */
#define MIN_PERIOD PWM_MSEC(100U)
#define MAX_PERIOD PWM_SEC(2U)

// timing variables
static uint32_t s_slow_pattern_period;
static uint32_t s_fast_pattern_period;
static uint32_t s_pulse;

static const struct pwm_dt_spec pwm_led0 = PWM_DT_SPEC_GET(PWM_LED_NODE);

/**
 * @brief Initialzation. Find the timing parameters (period, pulse) of different factors
 *        by calibration.
 *
 * @return 0 on success.
 * @return -ENODEV  device error.
 * @return -1  calibration failure.
 */
int fc_led_init(void)
{
    if (!pwm_is_ready_dt(&pwm_led0))
    {
        LOG_ERR("PWM device %s is not ready.", pwm_led0.dev->name);
        return -ENODEV;
    }

// update polarity flag according to system configuration
#if CONFIG_APP_LED_ACTIVE_LOW
    uint16_t flags = pwm_led0 | PWM_POLARITY_INVERTED;
#else
    uint16_t flags = pwm_led0.flags & PWM_POLARITY_NORMAL;
#endif
    pwm_set(pwm_led0.dev, pwm_led0.channel, pwm_led0.period, pwm_led0.period / 2U, flags);

    /*
     * Calibration. Find the best timing parameters (period, pulse) that a board supports
     * The slow pattern period is expected to be close to 1s, the fast pattern period
     * is expected to be 1/4 of the slow period but not less than 100ms. Use half the
     * fast period as the pulse for all patterns.
     */
    LOG_INF("Calibrating for channel %d...", pwm_led0.channel);
    s_slow_pattern_period = MAX_PERIOD;
    while (pwm_set_dt(&pwm_led0, s_slow_pattern_period, s_slow_pattern_period / 2U))
    {
        s_slow_pattern_period -= PWM_MSEC(20);
        if (s_slow_pattern_period < (2U * MIN_PERIOD))
        {
            LOG_ERR("PWM device does not support a period at least %lu.", 4U * MIN_PERIOD);
            return -1;
        }
    }

    s_fast_pattern_period = MAX(s_slow_pattern_period / 4U, MIN_PERIOD);
    s_pulse = s_fast_pattern_period / 2U;

    LOG_INF("Calibration suscessful. Slow period: %u ms, fast period: %u ms\n",
            s_slow_pattern_period / 1000000U,
            s_fast_pattern_period / 1000000U);

    return 0;
}

/**
 * @brief Switch to a new system status.
 *
 * @param new_status  the new status.
 *
 * @see main.h for the system status definition.
 */
void fc_led_switch(int new_status)
{
    switch (new_status)
    {
    case FC_SYSTEM_STATUS_IDLE:
        pwm_set_dt(&pwm_led0, s_slow_pattern_period, s_pulse);
        break;

    case FC_SYSTEM_STATUS_SAMPLING:
        pwm_set_dt(&pwm_led0, 0, 0);
        k_msleep(300);

        pwm_set_dt(&pwm_led0, s_fast_pattern_period, s_pulse);
        k_msleep(s_fast_pattern_period / 500000U);

        pwm_set_dt(&pwm_led0, 0, 0);
        k_msleep(300);
        break;

    case FC_SYSTEM_STATUS_ERROR:
        pwm_set_dt(&pwm_led0, s_fast_pattern_period, s_pulse);
        break;

    default:
        pwm_set_dt(&pwm_led0, 0, 0);
        LOG_WRN("Illegal system state: %d.", new_status);
    }
}

#else

//in case (e.g., in native_sim) PWM is not supported
int fc_led_init(void) { return 0;}
void fc_led_switch(int new_status) {}

#endif  /* #if DT_NODE_HAS_STATUS_OKAY(PWM_LED_NODE) */
