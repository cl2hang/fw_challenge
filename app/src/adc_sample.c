/**
 * @file  adc_sample.c
 * @brief Read VDD through an ADC channel.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#include "main.h"
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/adc/adc_emul.h>
#include <zephyr/sys/util.h>
#include <zephyr/pm/device.h>

LOG_MODULE_REGISTER(fc_adc);

/* ADC channels handle */
#if !DT_NODE_EXISTS(DT_PATH(zephyr_user)) || \
    !DT_NODE_HAS_PROP(DT_PATH(zephyr_user), io_channels)
#error "No suitable devicetree overlay specified"
#endif

#define DT_SPEC_AND_COMMA(node_id, prop, idx) \
    ADC_DT_SPEC_GET_BY_IDX(node_id, idx),

static const struct adc_dt_spec adc_channels[] = {
    DT_FOREACH_PROP_ELEM(DT_PATH(zephyr_user), io_channels,
                         DT_SPEC_AND_COMMA)};

/**
 * @brief Enable / disable the ADC device. Should disable ADC when system is idling.
 *
 * @param enabled true for ADC enable, false for disable.
 */
void fc_adc_enable(bool enabled)
{
    pm_device_action_run(adc_channels[0].dev, enabled ? PM_DEVICE_ACTION_RESUME : PM_DEVICE_ACTION_SUSPEND);
    if (enabled)
    {
        LOG_INF("ADC resumed to work!");
    }
    else
    {
        LOG_INF("ADC suspended for power conservation.");
    }
}

/**
 * @brief Initialzation. Check and set up the ADC channel.
 *
 * @return 0 on success.
 * @return -ENODEV  device error.
 * @return <0 ADC error.
 */
int fc_adc_init(void)
{

    /* Configure channels individually prior to sampling. */
    if (ARRAY_SIZE(adc_channels) <= 0)
    {
        LOG_ERR("No ADC channel available!");
        return -1;
    }

    if (!adc_is_ready_dt(&adc_channels[0]))
    {
        LOG_ERR("ADC controller device %s is not ready.", adc_channels[0].dev->name);
        return -ENODEV;
    }

    //set constent emulation voltage value in case the code is running on native-sim
    #if CONFIG_DT_HAS_ZEPHYR_ADC_EMUL_ENABLED
    int err = adc_emul_const_value_set(adc_channels[0].dev, adc_channels[0].channel_id, 3400);    
    err += adc_channel_setup_dt(&adc_channels[0]);
    #else
    int err = adc_channel_setup_dt(&adc_channels[0]);
    #endif

    if (err < 0)
    {
        LOG_ERR("Could not setup channel, error: %d.", err);
        return err;
    }

    // disable ADC by default
    fc_adc_enable(false);

    return 0;
}

/**
 * @brief Read the VDD voltage (in mV) through ADC.
 *
 * @return >=0 voltage value in mV
 * @return <0 ADC error
 */
int32_t fc_adc_read(void)
{

    int32_t val_mv;
    uint16_t buf;
    struct adc_sequence sequence = {
        .buffer = &buf,
        /* buffer size in bytes, not number of samples */
        .buffer_size = sizeof(buf),
    };

    (void)adc_sequence_init_dt(&adc_channels[0], &sequence);

    int err = adc_read_dt(&adc_channels[0], &sequence);
    if (err < 0)
    {
        LOG_ERR("ADC read failed, error: %d.", err);
        return err;
    }

    /*
     * If using differential mode, the 16 bit value
     * in the ADC sample buffer should be a signed 2's
     * complement value.
     */
    if (adc_channels[0].channel_cfg.differential)
    {
        val_mv = (int32_t)((int16_t)buf);
    }
    else
    {
        val_mv = (int32_t)buf;
    }
    LOG_DBG("Raw ADC output: %" PRId32, val_mv);

    err = adc_raw_to_millivolts_dt(&adc_channels[0], &val_mv);
    if (err < 0)
    {
        LOG_ERR("ADC value in mV is not available.");
        return err;
    }

    LOG_DBG("VDD Voltage: %" PRId32 "mV\n", val_mv);
    return val_mv;
}
