/**
 * pins.h - Hardware pin abstraction for ESP32 variants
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
  * File: include/pins.h
 * Contact: repository issue tracker
 * Contributors: Michael Garcia, Geoff Mcintyre and Codex
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Related decision: DEV-2026-12-22-003
 */

#pragma once

// Board selection - uncomment one
#if !defined(BOARD_ESP32_DEV) && !defined(BOARD_ESP32_S3) && !defined(BOARD_CUSTOM)
#define BOARD_ESP32_DEV
#endif
#if (defined(BOARD_ESP32_DEV) + defined(BOARD_ESP32_S3) + defined(BOARD_CUSTOM)) != 1
#error "Select exactly one legacy board profile"
#endif
// #define BOARD_ESP32_S3
// #define BOARD_CUSTOM

#ifdef BOARD_ESP32_DEV
  // Standard ESP32 DevKit pins
  #define PIN_I2C_SDA         21
  #define PIN_I2C_SCL         22
  
  #define PIN_LORA_SCK        SCK   // 18
  #define PIN_LORA_MISO       MISO  // 19
  #define PIN_LORA_MOSI       MOSI  // 23
  #define PIN_LORA_CS         12
  #define PIN_LORA_RST        13
  #define PIN_LORA_DIO0       27  // GPIO11 reserved for flash on classic ESP32
  
#elif defined(BOARD_ESP32_S3)
  // ESP32-S3 pins
  #define PIN_I2C_SDA         4
  #define PIN_I2C_SCL         5
  
  #define PIN_LORA_SCK        12
  #define PIN_LORA_MISO       13
  #define PIN_LORA_MOSI       11
  #define PIN_LORA_CS         10
  #define PIN_LORA_RST        9
  #define PIN_LORA_DIO0       8
  
#elif defined(BOARD_CUSTOM)
  // Custom board - define your pins here
  #define PIN_I2C_SDA         21
  #define PIN_I2C_SCL         22
  
  #define PIN_LORA_SCK        18
  #define PIN_LORA_MISO       19
  #define PIN_LORA_MOSI       23
  #define PIN_LORA_CS         5
  #define PIN_LORA_RST        14
  #define PIN_LORA_DIO0       2
  
#else
  #error "No board selected! Please define a board in pins.h"
#endif

// Reject accidental reuse of an SPI/control pin by I2C before compilation.
static_assert(PIN_I2C_SDA != PIN_I2C_SCL, "I2C pin collision");
static_assert(PIN_I2C_SDA != PIN_LORA_SCK && PIN_I2C_SDA != PIN_LORA_MISO &&
              PIN_I2C_SDA != PIN_LORA_MOSI && PIN_I2C_SDA != PIN_LORA_CS &&
              PIN_I2C_SDA != PIN_LORA_RST && PIN_I2C_SDA != PIN_LORA_DIO0 &&
              PIN_I2C_SCL != PIN_LORA_SCK && PIN_I2C_SCL != PIN_LORA_MISO &&
              PIN_I2C_SCL != PIN_LORA_MOSI && PIN_I2C_SCL != PIN_LORA_CS &&
              PIN_I2C_SCL != PIN_LORA_RST && PIN_I2C_SCL != PIN_LORA_DIO0,
              "I2C/LoRa pin collision");
