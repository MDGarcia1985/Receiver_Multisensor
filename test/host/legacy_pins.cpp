/*
 * File: test/host/legacy_pins.cpp
 * Purpose: Compile legacy profiles without the embedded SDK.
 * Contributors: Michael Garcia and Codex; contact: repository issue tracker.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Related decision: DEV-2026-12-22-003
 */
constexpr int SCK=18, MISO=19, MOSI=23;
#include "pins.h"
int main(){return 0;}
