/*
 * File: zephyr/src/main.c
 * Purpose: Native Zephyr Heltec V3 C1001 UART and SX1262 bench backend.
 * Contributors: Michael Garcia and Codex; contact: repository issue tracker.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Related decisions: DEV-2026-12-22-001, DEV-2026-12-22-002
 */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/drivers/lora.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>
#include "radar_core.h"
#include "hardware_config.h"
#define RADAR_NODE DT_ALIAS(radar_uart)
#define RADIO_NODE DT_ALIAS(lora0)
/* Refuse a Zephyr board revision whose radio control/CS map differs from YSL. */
BUILD_ASSERT(DT_GPIO_PIN(RADIO_NODE, reset_gpios)==RADIO_RESET, "YSL reset mismatch");
BUILD_ASSERT(DT_GPIO_PIN(RADIO_NODE, busy_gpios)==RADIO_BUSY, "YSL busy mismatch");
BUILD_ASSERT(DT_GPIO_PIN(RADIO_NODE, dio1_gpios)==RADIO_DIO1, "YSL DIO1 mismatch");
BUILD_ASSERT(DT_GPIO_PIN_BY_IDX(DT_BUS(RADIO_NODE), cs_gpios, 0)==RADIO_CS, "YSL CS mismatch");
static const struct device *const radar_uart=DEVICE_DT_GET(RADAR_NODE);
#if defined(CONFIG_RADAR_ENABLE_RF)
static const struct device *const radio=DEVICE_DT_GET(RADIO_NODE);
#endif
/* Native transport adapter: one UART owner, polling is bounded by core. */
static int get_byte(void){unsigned char b;return uart_poll_in(radar_uart,&b)==0?b:-1;}
static void put_bytes(const uint8_t *p,size_t n){for(size_t i=0;i<n;i++)uart_poll_out(radar_uart,p[i]);}
static uint32_t clock_ms(void){return k_uptime_get_32();}
static void wait_ms(uint32_t ms){k_msleep(ms);}
static const radar_io io={get_byte,put_bytes,clock_ms,wait_ms};
/* Purpose: Run acquisition and optional RF, using board-provided lora0.
 * Design: Explicit RF enable, confirmed mode, no cached biometric values.
 * Workflow: Zephyr application main. Data Handoff: console and optional packets. */
int main(void){
    if(!device_is_ready(radar_uart)){printk("Radar UART unavailable\n");return 1;}
#if defined(CONFIG_RADAR_ENABLE_RF)
    struct lora_modem_config conf={
        .frequency=RADIO_FREQ_HZ,.bandwidth=BW_125_KHZ,.datarate=SF_7,
        .coding_rate=CR_4_5,.preamble_len=RADIO_PREAMBLE,.tx_power=RADIO_TX_DBM,
        .tx=true,.public_network=false,.iq_inverted=false,.packet_crc_disable=false
    };
    bool radio_ready=device_is_ready(radio) && lora_config(radio,&conf)==0;
    if(!radio_ready) printk("Radio init failed; local acquisition only\n");
#endif
    k_msleep(10000);
    if(!radar_enable_sleep(&io)) printk("C1001 sleep mode not confirmed\n");
    uint32_t sequence=0;
    for(;;){
        radar_sample s=radar_poll(&io);char packet[96];
        int n=radar_format(packet,sizeof packet,&s,sequence++);
        if(n>0){
            printk("%s\n",packet);
#if defined(CONFIG_RADAR_ENABLE_RF)
            if(radio_ready && lora_send(radio,(uint8_t*)packet,(uint32_t)n)!=0)
                printk("RF send failure\n");
#endif
        }
        if(!s.sleep_mode) radar_enable_sleep(&io);
        k_msleep(RADAR_PERIOD_MS);
    }
}
