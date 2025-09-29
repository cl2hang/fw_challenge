#
# Copyright (c) 2025 CZ
#
# SPDX-License-Identifier: Apache-2.0
#

cmake_minimum_required(VERSION 3.20.0)

set(DTC_OVERLAY_FILE "${CMAKE_CURRENT_SOURCE_DIR}/../../app/boards/native_sim.overlay")
set(KCONFIG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../app/Kconfig")
set(EXTRA_CONF_FILE "${CMAKE_CURRENT_SOURCE_DIR}/../../app/prj.conf")

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(ztest_app_config)

target_sources(app PRIVATE src/main.c)

target_include_directories(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app/include)
