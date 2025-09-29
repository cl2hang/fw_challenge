/**
 * @file  main.c
 * @brief App configuration tests.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#include "app_config.h" 
#include <zephyr/ztest.h>

ZTEST_SUITE(app_config_tests, NULL, NULL, NULL, NULL, NULL);

/**
 * @brief The config of sampling interval is defined
 *        in both the device tree overlay and "prj.conf". The definition in the
 *        device tree overlay should prevail.
 */
ZTEST(app_config_tests, test_config_precedence_logic_1)
{
    //the value we got
    int x = FC_SAMPLE_INTERVAL_MS;

    //the value we want
    #if DT_NODE_HAS_PROP(DT_APP_NODE, sample_interval_ms)
        int y = DT_PROP(DT_APP_NODE, sample_interval_ms);
    #else
        int y = CONFIG_APP_SAMPLE_INTERVAL_MS;    
    #endif
        
    zassert_equal(x, y, "Wrong value precedence for sample interval!");
}


/**
 * @brief The config of voltage threshold is defined
 *        in both the device tree overlay and "prj.conf". The definition in the
 *        device tree overlay should prevail.
 */
ZTEST(app_config_tests, test_config_precedence_logic_2)
{
    //the value we got
    int x = FC_VOLTAGE_THRESHOLD_MV;

    //the value we want
    #if DT_NODE_HAS_PROP(DT_APP_NODE, voltage_threshold_mv)
        int y = DT_PROP(DT_APP_NODE, voltage_threshold_mv);
    #else
        int y = CONFIG_APP_VOLTAGE_THRESHOLD_MV;    
    #endif
        
    zassert_equal(x, y, "Wrong value precedence for sample interval!");
}
