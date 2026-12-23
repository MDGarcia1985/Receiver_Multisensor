/*
 * File: test/host/radar_test.c
 * Purpose: Exercise shared parser and telemetry without device dependencies.
 * Contributors: Michael Garcia and Codex; contact: repository issue tracker.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Related decisions: DEV-2026-12-22-002
 */
#include "radar_core.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t queue[256];
static size_t cursor, length;
static uint32_t ticks;
static int fault, mode=2, presence=1, heart=77, breath=16;
/* Synthetic test transport: advances clock even in continuous noise. */
static int read_byte(void){ticks++;return cursor<length?queue[cursor++]:-1;}
static uint32_t now(void){return ticks;}
static void sleep_ms(uint32_t ms){ticks+=ms;}
/* Purpose: Create a synthetic response independent of production encoder.
 * Design: Explicit frame layout and checksum with injected corruption.
 * Workflow: Called by fake transport. Data Handoff: queued response bytes. */
static void response(uint8_t control,uint8_t cmd,uint8_t v){
    uint8_t frame[10]={0x53,0x59,control,cmd,0,1,v,0,0x54,0x43};
    unsigned sum=0;
    for(int i=0;i<7;i++)sum+=frame[i];
    frame[7]=(uint8_t)sum;
    memcpy(queue+length,frame,10);length+=10;
}
/* Purpose: Emulate request/response and fault scenarios.
 * Design: No dependencies on production parser.
 * Workflow: Shared query calls write. Data Handoff: bounded synthetic UART.
 */
static void write_bytes(const uint8_t *p,size_t n){
    assert(n==10);cursor=length=0;
    if(fault==1)return;
    if(p[2]==2&&p[3]==8){mode=p[6];return;}
    int v=p[2]==2?mode:p[2]==0x80?presence:p[2]==0x85?heart:breath;
    if(fault==4){queue[length++]=0x77;response(0x84,0x82,7);}
    if(fault==5){uint8_t huge[]={0x53,0x59,0x85,0x82,0xFF,0xFF};memcpy(queue,huge,sizeof huge);length=sizeof huge;}
    response(p[2],p[3],(uint8_t)v);
    if(fault==2)queue[length-3]^=0xff;
    if(fault==3)queue[length-1]^=0xff;
}
static const radar_io io={read_byte,write_bytes,now,sleep_ms};
/* Purpose: Verify framing, validity, faults, mode and serialization.
 * Design: Assert exact values and failed-query non-overwrite.
 * Workflow: Host process under compiler warnings/sanitizers.
 * Data Handoff: Nonzero on assertion failure, PASS text on success. */
int main(void){
    uint8_t cmd[10], value=99;
    radar_request(0x85,0x82,0x0f,cmd);
    const uint8_t expected[]={0x53,0x59,0x85,0x82,0,1,0x0f,0xc3,0x54,0x43};
    assert(memcmp(cmd,expected,10)==0);
    assert(radar_query(&io,0x85,0x82,&value)&&value==77);
    for(fault=1;fault<=3;fault++){
        value=99;uint32_t start=ticks;
        assert(!radar_query(&io,0x85,0x82,&value)&&value==99);
        assert((uint32_t)(ticks-start)<1200);
    }
    for(fault=4;fault<=5;fault++)assert(radar_query(&io,0x85,0x82,&value)&&value==77);
    fault=0;mode=1;assert(radar_enable_sleep(&io)&&mode==2);
    radar_sample s=radar_poll(&io);
    assert(s.sleep_mode&&s.presence==1&&s.heart_bpm==77&&s.respiration_rpm==16);
    heart=255;breath=0;s=radar_poll(&io);assert(s.heart_bpm==-1&&s.respiration_rpm==-1);
    heart=77;breath=16;presence=0;s=radar_poll(&io);assert(s.presence==0&&s.heart_bpm==-1&&s.respiration_rpm==-1);
    fault=1;s=radar_poll(&io);assert(!s.sleep_mode&&s.presence==-1&&s.heart_bpm==-1&&s.respiration_rpm==-1);
    fault=0;presence=1;s=radar_poll(&io);assert(s.heart_bpm==77);
    char msg[96];s.completed_ms=1234;
    assert(radar_format(msg,sizeof msg,&s,42)>0);
    assert(strcmp(msg,"C1001/1,42,1234,1,1,77,16")==0);
    assert(radar_format(msg,3,&s,42)==-1);
    ticks=UINT32_MAX-100;fault=1;assert(!radar_query(&io,0x85,0x82,&value));
    puts("PASS: framing, corruption, timeout/wrap, resync, mode, presence, rates, recovery and bounded serialization");
}
