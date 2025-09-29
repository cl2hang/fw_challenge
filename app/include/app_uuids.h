/**
 * @file  app_uuids.h
 * @brief Application wide UUIDs definition.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#ifndef _APP_UUIDS_H_
#define _APP_UUIDS_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <zephyr/bluetooth/uuid.h>

/* only build the content if "CONFIG_BT=y" */
#if CONFIG_BT

/**
 *  @brief FCS (FW Challenge Service) UUID
 */
#define FC_UUID_FCS_VAL_ENCODE BT_UUID_128_ENCODE(0x56435452, 0x0000, 0x0001, 0x435A, 0x46774368616E)
#define FC_UUID_FCS \
    BT_UUID_DECLARE_128(FC_UUID_FCS_VAL_ENCODE)

/**
 *  @brief VDD Voltage (mV) UUID
 */
#define FC_UUID_VOLT_MV_VAL_ENCODE BT_UUID_128_ENCODE(0x56435452, 0x0001, 0x0001, 0x435A, 0x46774368616E)
#define FC_UUID_VOLT_MV \
    BT_UUID_DECLARE_128(FC_UUID_VOLT_MV_VAL_ENCODE)

/**
 *  @brief Sample Interval (ms) UUID
 */
#define FC_UUID_INTV_MS_VAL_ENCODE BT_UUID_128_ENCODE(0x56435452, 0x0002, 0x0001, 0x435A, 0x46774368616E)
#define FC_UUID_INTV_MS \
    BT_UUID_DECLARE_128(FC_UUID_INTV_MS_VAL_ENCODE)

#endif /* CONFIG_BT */

#ifdef __cplusplus
}
#endif

#endif /* _APP_UUIDS_H_ */
