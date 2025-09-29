#
# Copyright (c) 2025 CZ
#
# SPDX-License-Identifier: Apache-2.0
#

cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(ztest_ble_codec)

target_sources(app PRIVATE src/main.c)

#import code from "app"
target_sources(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app/src/app_util.c)
target_include_directories(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app/include)