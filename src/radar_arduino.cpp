/*
 * File: src/radar_arduino.cpp
 * Purpose: Arduino Heltec V3 C1001 acquisition and optional SX1262 bench TX.
 * Contributors: Michael Garcia and Codex; contact: repository issue tracker.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Constraints: RF disabled by default; no safety or medical use.
 * Related decisions: DEV-2026-12-22-001, DEV-2026-12-22-002
 */
#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>
#include "radar_core.h"
#include "../generated/hardware_config.h"
#ifndef RADAR_ENABLE_RF
#define RADAR_ENABLE_RF 0
#endif
static HardwareSerial radar_uart(1);
#if RADAR_ENABLE_RF
static SX1262 radio = new Module(RADIO_CS,RADIO_DIO1,RADIO_RESET,RADIO_BUSY);
static bool radio_ready;
#endif
static uint32_t sequence;
/* Platform transport: single owner, byte or -1, bounded by shared query. */
static int get_byte(){return radar_uart.read();}
static void put_bytes(const uint8_t *p,size_t n){radar_uart.write(p,n);}
static uint32_t clock_ms(){return millis();}
static void wait_ms(uint32_t ms){delay(ms);}
static const radar_io io={get_byte,put_bytes,clock_ms,wait_ms};
/* Purpose: Initialize configured UART/radio. Design: Radio opt-in only.
 * Workflow: Single Arduino setup. Data Handoff: hardware readiness and logs. */
void setup(){
    Serial.begin(115200);
    radar_uart.begin(RADAR_BAUD,SERIAL_8N1,RADAR_RX_PIN,RADAR_TX_PIN);
#if RADAR_ENABLE_RF
    SPI.begin(RADIO_SCK,RADIO_MISO,RADIO_MOSI,RADIO_CS);
    radio_ready=radio.begin(RADIO_FREQ_HZ/1000000.0,RADIO_BW_KHZ,RADIO_SF,
        RADIO_CR,RADIOLIB_SX126X_SYNC_WORD_PRIVATE,RADIO_TX_DBM,RADIO_PREAMBLE,1.8)==RADIOLIB_ERR_NONE;
    if(radio_ready) radio_ready=radio.setDio2AsRfSwitch(true)==RADIOLIB_ERR_NONE;
    if(radio_ready) radio_ready=radio.setCRC(2)==RADIOLIB_ERR_NONE;
    if(!radio_ready) Serial.println("Radio init failed; local acquisition only");
#endif
    delay(10000);
    if(!radar_enable_sleep(&io)) Serial.println("C1001 sleep mode not confirmed");
}
/* Purpose: Sample and publish one immutable cycle. Design: No shared-state mutex
 * or stale cache; retry mode only when unconfirmed. Workflow: Arduino loop.
 * Data Handoff: versioned serial record and optional raw LoRa packet. */
void loop(){
    radar_sample s=radar_poll(&io);
    char packet[96];
    int n=radar_format(packet,sizeof packet,&s,sequence++);
    if(n>0){
        Serial.println(packet);
#if RADAR_ENABLE_RF
        if(radio_ready && radio.transmit((uint8_t*)packet,(size_t)n)!=RADIOLIB_ERR_NONE)
            Serial.println("RF send failure");
#endif
    }
    if(!s.sleep_mode) radar_enable_sleep(&io);
    delay(RADAR_PERIOD_MS);
}
