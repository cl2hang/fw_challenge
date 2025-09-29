/**
 * @file  nvs_persist.c
 * @brief Persist sampling count with NVS.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#include "main.h"
#include <zephyr/device.h>
#include <zephyr/drivers/flash.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/fs/nvs.h>

LOG_MODULE_REGISTER(fc_nvs);

/* NVS device handle */
#define NVS_PARTITION storage_partition
#define NVS_PARTITION_DEVICE FIXED_PARTITION_DEVICE(NVS_PARTITION)
#define NVS_PARTITION_OFFSET FIXED_PARTITION_OFFSET(NVS_PARTITION)

static struct nvs_fs s_fs;

// the only data entry
#define SAMPLE_COUNT_ID 1
static uint32_t s_sample_count = 0;

/**
 * @brief Initialzation. Set up NVS and load the persisted value.
 *
 * @return 0 on success.
 * @return -ENODEV  flash device error.
 * @return -1  NVS failure.
 */
int fc_nvs_init(void)
{
    int rc = 0;
    struct flash_pages_info info;

    /* define the nvs file system by settings with:
     *	sector_size equal to the pagesize,
     *	3 sectors
     *	starting at NVS_PARTITION_OFFSET
     */
    s_fs.flash_device = NVS_PARTITION_DEVICE;
    if (!device_is_ready(s_fs.flash_device))
    {
        LOG_ERR("Flash device %s is not ready.", s_fs.flash_device->name);
        return -ENODEV;
    }
    s_fs.offset = NVS_PARTITION_OFFSET;
    rc = flash_get_page_info_by_offs(s_fs.flash_device, s_fs.offset, &info);
    if (rc)
    {
        LOG_ERR("Unable to get page info, rc=%d.", rc);
        return -1;
    }
    s_fs.sector_size = info.size;
    s_fs.sector_count = 3U;

    rc = nvs_mount(&s_fs);
    if (rc)
    {
        LOG_ERR("Flash Init failed, rc=%d.", rc);
        return -1;
    }

    // load the persisted value at initialization
    rc = nvs_read(&s_fs, SAMPLE_COUNT_ID, &s_sample_count, sizeof(uint32_t));
    if (rc <= 0)
    {
        s_sample_count = 0;
    }
    LOG_DBG("Previously stored sample count: %" PRId32, s_sample_count);

    return 0;
}

/**
 * @brief Read the persisted sampler count value.
 *
 * @return the value.
 */
uint32_t fc_nvs_read_sample_count(void)
{
    return s_sample_count;
}

/**
 * @brief Increment the sample count and persist it in NVS.
 *
 * @return 0 on success.
 * @return <0  NVS write failure.
 */
int fc_nvs_inc_sample_count(void)
{
    s_sample_count++;
    int ret = nvs_write(&s_fs, SAMPLE_COUNT_ID, (void *)(&s_sample_count), sizeof(uint32_t));
    if (ret < 0)
    {
        LOG_ERR("Fail to persist value to NVS. Error: %d", s_sample_count);
        s_sample_count--; // fail to persist, restore old value
        return ret;
    }

    LOG_DBG("New sample count: %" PRId32, s_sample_count);
    return 0;
}