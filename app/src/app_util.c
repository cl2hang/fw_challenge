/**
 * @file  app_util.c
 * @brief Provide utility functions for other modules.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#include "main.h"

#define FC_MIN_INTV 100
#define FC_MAX_INTV 60000


/**
 * @brief encode a unit32_t in Little Endian format
 * 
 * @param v the unint32_t value
 * @param buf the 4-byte result
 */
void fc_util_encode(uint32_t v, uint8_t *buf)
{
    for (int i = 0; i < 4; i++)
    {
        buf[i] = (uint8_t)(v & 0xFF);
        v >>= 8;
    }
}

/**
 * @brief decode to a unit32_t from data following Little Endian format
 * 
 * @param buf the encoded bytes
 * @param len the size of the buffer
 * 
 * @return the decoded unit32_t value
 */
uint32_t fc_util_decode(uint8_t *buf, int len)
{

    if (len <= 0)
    {
        return 0;
    }

    uint32_t v = 0;
    for (int i = len - 1; i >= 0; i--)
    {
        v <<= 8;
        v += buf[i];
    }

    return v;
}

/**
 * @brief check if a sample interval value (in ms) falls in the 
 *        given range of 100-60000ms
 * 
 * @param v the sample interval value
 * 
 * @return true if the condition holds, false otherwise
 */
bool fc_util_intv_range_check(uint32_t v)
{
    return (v >= FC_MIN_INTV) && (v <= FC_MAX_INTV);
}
