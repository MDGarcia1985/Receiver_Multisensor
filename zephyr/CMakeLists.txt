# File: zephyr/CMakeLists.txt — native app sharing C1001 protocol.
# Contributors: Michael Garcia and Codex; contact: repository issue tracker.
# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(receiver_c1001)
target_sources(app PRIVATE src/main.c ../src/radar_core.c)
target_include_directories(app PRIVATE ../include ../generated)
