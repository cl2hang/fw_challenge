/**
 * @file  app_config.h
 * @brief System configuration.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>

/**
 * The Policy: 
 * Once a configuration item is both declared in DT and KConfig symbols,
 * the configuration of DT should prevail since it's more dev board
 * related. The definitions with KConfig symbols are seen as a
 * general configuration for the app without considering the difference
 * of the underlying hardware.
 */

/* use the configuration from device tree overlay if existed */
#define DT_APP_NODE DT_PATH(app)
#if DT_NODE_EXISTS(DT_APP_NODE) && DT_NODE_HAS_COMPAT(DT_APP_NODE, app_config)

#if DT_NODE_HAS_PROP(DT_APP_NODE, sample_interval_ms)
#define FC_SAMPLE_INTERVAL_MS DT_PROP(DT_APP_NODE, sample_interval_ms)
#endif

#if DT_NODE_HAS_PROP(DT_APP_NODE, voltage_threshold_mv)
#define FC_VOLTAGE_THRESHOLD_MV DT_PROP(DT_APP_NODE, voltage_threshold_mv)
#endif

#if DT_NODE_HAS_PROP(DT_APP_NODE, enable_ble)
#define FC_BLE_ENABLED DT_PROP(DT_APP_NODE, enable_ble)
#else
#define FC_BLE_ENABLED true
#endif

#endif

/* otherwise, use the configuration from KConfig definition if existed */
#if !defined(FC_SAMPLE_INTERVAL_MS)
#define FC_SAMPLE_INTERVAL_MS CONFIG_APP_SAMPLE_INTERVAL_MS
#endif

#if !defined(FC_VOLTAGE_THRESHOLD_MV)
#define FC_VOLTAGE_THRESHOLD_MV CONFIG_APP_VOLTAGE_THRESHOLD_MV
#endif