/**
 * LoRaLink.cpp - LoRa radio communication implementation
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
  * File: src/LoRaLink.cpp
 * Contact: repository issue tracker
 * Contributors: Michael Garcia, Geoff Mcintyre and Codex
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Related decision: DEV-2026-12-22-003
 */

#include "LoRaLink.h"
#include "GlobalContext.h"
#include "SensorDataAccess.h"
#include "Logger.h"
#include <cmath>

/** Purpose: Configure the legacy SX127x radio.
 * Design: Explicit SPI pin initialization; only communication owner retries.
 * Workflow: Setup before workers or comms task afterward.
 * Data Handoff: Returns readiness and creates remote hub registration.
 */
bool initializeLoRa() {
  getGlobalContext().loraActive = false;
  SPI.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, PIN_LORA_CS);
  Serial.println("\n========== Initializing LoRa ==========");
  Serial.println("Pin Configuration:");
  Serial.print("  SCK:  GPIO "); Serial.println(PIN_LORA_SCK);
  Serial.print("  MISO: GPIO "); Serial.println(PIN_LORA_MISO);
  Serial.print("  MOSI: GPIO "); Serial.println(PIN_LORA_MOSI);
  Serial.print("  CS:   GPIO "); Serial.println(PIN_LORA_CS);
  Serial.print("  RST:  GPIO "); Serial.println(PIN_LORA_RST);
  Serial.print("  DIO0: GPIO "); Serial.println(PIN_LORA_DIO0);
  Serial.println();
  
  LoRa.setPins(PIN_LORA_CS, PIN_LORA_RST, PIN_LORA_DIO0);
  
  Serial.println("Attempting LoRa.begin(915E6)...");
  if (!LoRa.begin(915E6)) {
    logError("LoRa initialization failed at 915MHz");
    logInfo("Check: wiring, pin definitions, 3.3V power, antenna connection");
    return false;
  }
  
  logNetworkEvent("LoRa", "INITIALIZED", "915MHz ready for transmission");
  getGlobalContext().loraActive = true;
  
  logInfo("Creating LoRa sensor hub configuration");
  delay(100);
  
  createHub("Greenhouse", "Temperature,Humidity,Lux,Distance", "1,2,1,2");
  return true;
}

/** Purpose: Announce legacy hub field names.
 * Design: Preserve legacy wire format.
 * Workflow: Radio owner after successful initialization.
 * Data Handoff: Sends registration packet, logs failures.
 */
void createHub(const char* hubName, const char* sensorNames, const char* types) {
  if (!getGlobalContext().loraActive) {
    Serial.println("ERROR: Cannot create hub - LoRa not active!");
    return;
  }
  
  if (!hubName || !sensorNames || !types) {
    Serial.println("ERROR: Invalid parameters for hub creation");
    return;
  }
  
  if (!LoRa.beginPacket()) {
    Serial.println("ERROR: Failed to begin LoRa packet");
    return;
  }
  
  LoRa.print("    ");
  LoRa.print("CH");
  LoRa.print(">");
  LoRa.print(hubName);
  LoRa.print(":");
  LoRa.print(sensorNames);
  LoRa.print(":");
  LoRa.print(types);
  
  if (!LoRa.endPacket()) {
    Serial.println("ERROR: Failed to send LoRa packet");
    return;
  }
  
  Serial.print("LoRa: Hub created - ");
  Serial.println(hubName);
  Serial.print("  Sensors: ");
  Serial.println(sensorNames);
  Serial.print("  Types: ");
  Serial.println(types);
}

/** Purpose: Transmit legacy sensor snapshot.
 * Design: Accessor owns the mutex, release before radio I/O.
 * Workflow: Call from comms task without holding sensorDataMutex.
 * Data Handoff: Returns true only when radio reports packet completion.
 */
bool pushAllData(const char* hubName) {
  if (!getGlobalContext().loraActive) {
    Serial.println("ERROR: Cannot send data - LoRa not active!");
    return false;
  }
  
  if (!hubName) {
    Serial.println("ERROR: Invalid hub name");
    return false;
  }
  
  int temp;
  float humidity, distance;
  int lux;
  
  if (!getAllSensorData(&temp, &humidity, &lux, &distance)) {
    Serial.println("ERROR: Failed to read sensor data");
    return false;
  }
  
  // Log structured sensor telemetry data
  logSensorData(temp, humidity, lux, distance);
  
  if (!LoRa.beginPacket()) {
    Serial.println("ERROR: Failed to begin LoRa packet");
    return false;
  }
  
  LoRa.print("    ");
  LoRa.print("PD");
  LoRa.print(">");
  LoRa.print(hubName);
  LoRa.print(":");
  LoRa.print(temp);
  LoRa.print(",");
  LoRa.print(humidity, 1);
  LoRa.print(",");
  LoRa.print(lux);
  LoRa.print(",");
  LoRa.print(distance, 2);
  LoRa.print(",");
  
  if (!LoRa.endPacket()) {
    logError("LoRa packet transmission failed");
    return false;
  }
  
  logNetworkEvent("LoRa", "DATA_TX", "Sensor data transmitted successfully");
  
  updateSensorTimestamp(&getGlobalContext().sensors.lastLoRaTransmit);
  return true;
}

