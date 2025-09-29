/**
 * @file  main.c
 * @brief BLE codec testing.
 *
 * Copyright (c) 2025 CZ
 *
 * SSPDX-License-Identifier: Apache-2.0
 **/

#include "main.h"
#include <zephyr/ztest.h>
#include <zephyr/types.h>

ZTEST_SUITE(ble_codec_tests, NULL, NULL, NULL, NULL, NULL);

/**
 * @brief Test if the  codec result of a uint32_t value (0xabcdefgh)
 *        follows Little Endian.
 * @see   fc_util_encode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_encoding_1)
{
    //x: the result encoding
    uint8_t x[4];
    fc_util_encode(0x12345678, x);
    
    //z: the expected encoding
    uint8_t y[4] = {0x78, 0x56, 0x34, 0x12}; 

    for(int i=0; i<4; i++) {
        zassert_equal(x[i], y[i], "Wrong encoding for 0x12345678!");
    }   
}

/**
 * @brief Test if the  codec result of a uint32_t value (0xabcdef)
 *        follows Little Endian.
 * @see   fc_util_encode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_encoding_2)
{
    //x: the result encoding
    uint8_t x[4];
    fc_util_encode(0x123456, x);
    
    //z: the expected encoding
    uint8_t y[4] = {0x56, 0x34, 0x12, 0x00}; 

    for(int i=0; i<4; i++) {
        zassert_equal(x[i], y[i], "Wrong encoding for 0x123456!");
    } 
}


/**
 * @brief Test if the  codec result of a uint32_t value (0xabcd)
 *        follows Little Endian.
 * @see   fc_util_encode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_encoding_3)
{
    //x: the result encoding
    uint8_t x[4];
    fc_util_encode(0x1234, x);
    
    //z: the expected encoding
    uint8_t y[4] = {0x34, 0x12, 0x00, 0x00}; 

    for(int i=0; i<4; i++) {
        zassert_equal(x[i], y[i], "Wrong encoding for 0x1234!");
    }  
}

/**
 * @brief Test if the  codec result of a uint32_t value (0xab)
 *        follows Little Endian.
 * @see   fc_util_encode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_encoding_4)
{
    //x: the result encoding
    uint8_t x[4];
    fc_util_encode(0x12, x);
    
    //z: the expected encoding
    uint8_t y[4] = {0x12, 0x00, 0x00, 0x00}; 

    for(int i=0; i<4; i++) {
        zassert_equal(x[i], y[i], "Wrong encoding for 0x12!");
    }   
}

/**
 * @brief Test if the  codec result of a uint32_t value 0
 *        follows Little Endian.
 * @see   fc_util_encode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_encoding_5)
{
    //x: the result encoding
    uint8_t x[4];
    fc_util_encode(0, x);
    
    //z: the expected encoding
    uint8_t y[4] = {0x00, 0x00, 0x00, 0x00}; 

    for(int i=0; i<4; i++) {
        zassert_equal(x[i], y[i], "Wrong encoding for 0!");
    }   
}


/**
 * @brief Test if decoding of 4 bytes to uint32_t follows Little Endian.
 * @see   fc_util_decode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_decoding_1)
{
    uint8_t x[4] = {0x78, 0x56, 0x34, 0x12};
    uint32_t y = fc_util_decode(x, 4);
    zassert_equal(y, 0x12345678, "Wrong decoding for 0x12345678!");
}

/**
 * @brief Test if decoding of 3 bytes to uint32_t follows Little Endian.
 * @see   fc_util_decode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_decoding_2)
{
    uint8_t x[3] = {0x56, 0x34, 0x12};
    uint32_t y = fc_util_decode(x, 3);
    zassert_equal(y, 0x123456, "Wrong decoding for 0x123456!");
}


/**
 * @brief Test if decoding of 2 bytes to uint32_t follows Little Endian.
 * @see   fc_util_decode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_decoding_3)
{
    uint8_t x[2] = {0x34, 0x12};
    uint32_t y = fc_util_decode(x, 2);
    zassert_equal(y, 0x1234, "Wrong decoding for 0x1234!");
}


/**
 * @brief Test if decoding of 1 byte to uint32_t follows Little Endian.
 * @see   fc_util_decode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_decoding_4)
{
    uint8_t x[1] = {0x12};
    uint32_t y = fc_util_decode(x, 1);
    zassert_equal(y, 0x12, "Wrong decoding for 0x12!");
}

/**
 * @brief Test decoding for no bytes to uint32_t.
 * @see   fc_util_decode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_decoding_5)
{
    uint8_t* x = NULL;
    uint32_t y = fc_util_decode(x, 0);
    zassert_equal(y, 0, "Wrong decoding for no bytes!");
}

/**
 * @brief Test sample interval range (valid value).
 * @see   fc_util_decode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_intv_range_1)
{
    zassert_true(fc_util_intv_range_check(2000), "It's a valid value.");
}

/**
 * @brief Test sample interval range (border value).
 * @see   fc_util_decode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_intv_range_2)
{
    zassert_true(fc_util_intv_range_check(100), "Border value 100 is valid.");
}

/**
 * @brief Test sample interval range (border value).
 * @see   fc_util_decode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_intv_range_3)
{
    zassert_true(fc_util_intv_range_check(60000), "Border value 100 is valid.");
}

/**
 * @brief Test sample interval range (invalid value).
 * @see   fc_util_decode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_intv_range_4)
{
    zassert_false(fc_util_intv_range_check(50), "The value is too small.");
}

/**
 * @brief Test sample interval range (invalid value).
 * @see   fc_util_decode() in app/src/app_util.c
 */
ZTEST(ble_codec_tests, test_intv_range_5)
{
    zassert_false(fc_util_intv_range_check(100000), "The value is too big.");
}

