/**
 * GlobalContext.cpp - Centralized system state management implementation
 * 
 * Copyright (C) 2025 Michael Garcia, M&E Design
 * Based on original .ino by Geoff Mcintyre of Mr.Industries (https://mr.industries/)
 * 
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
  * File: src/GlobalContext.cpp
 * Contact: repository issue tracker
 * Contributors: Michael Garcia, Geoff Mcintyre and Codex
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Related decision: DEV-2026-12-22-003
 */

#include "GlobalContext.h"

static GlobalContext g_context{};

GlobalContext& getGlobalContext() {
  return g_context;
}

/** Purpose: Reset legacy runtime state.
 * Design: Only invoked before worker startup; atomic radio readiness supports
 * later cross-task observations.
 * Workflow: Arduino setup.
 * Data Handoff: Initializes context without obsolete nowSerial member.
 */
void initializeGlobalContext() {
  g_context.sensors = {0, 0.0, 0, 0.0, 0, 0, 0};
  g_context.loraActive = false;
  g_context.nowSerialActive = false;
  g_context.macAddressSet = false;
  g_context.receivedMessageLen = 0;
  g_context.currentTime = 0;
}