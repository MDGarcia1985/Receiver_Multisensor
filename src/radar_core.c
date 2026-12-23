/*
 * File: src/radar_core.c
 * Purpose: Bounded C1001 request/response framing and experimental telemetry.
 * Contributors: Michael Garcia and Codex; contact: repository issue tracker.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Related decisions: DEV-2026-12-22-002
 * Protocol reference: DFRobot/DFRobot_HumanDetection (MIT), query IDs and framing.
 */
#include "radar_core.h"
#include <stdio.h>
#define FRAME_CAP 64
#define QUERY_TIMEOUT_MS 800u
/* Purpose: Compute modulo-256 frame checksum. Design: unsigned wrapping.
 * Workflow: Encode and validate frames. Data Handoff: checksum byte. */
static uint8_t checksum(const uint8_t *buf, size_t n) {
    uint8_t sum=0;
    for(size_t i=0;i<n;i++) sum=(uint8_t)(sum+buf[i]);
    return sum;
}
/* Purpose: Encode a one-byte command. Design: big-endian length and fixed tails.
 * Workflow: Query or set mode. Data Handoff: ten-byte caller-owned frame. */
void radar_request(uint8_t control, uint8_t command, uint8_t value, uint8_t out[10]) {
    out[0]=0x53; out[1]=0x59; out[2]=control; out[3]=command;
    out[4]=0; out[5]=1; out[6]=value; out[7]=checksum(out,7);
    out[8]=0x54; out[9]=0x43;
}
/* Purpose: Obtain exactly one matching response.
 * Design: Bounded buffers, timeout incl. noise, length/checksum/tail validation.
 * Workflow: Called by single UART owner; skip unrelated/unsolicited frames.
 * Data Handoff: value written only on success. */
bool radar_query(const radar_io *io, uint8_t control, uint8_t command, uint8_t *value) {
    uint8_t request[10], buf[FRAME_CAP+9];
    size_t n=0, total=0;
    if (!io || !value) return false;
    /* Bound the pre-query discard; avoid an infinite drain under continuous data. */
    for(unsigned i=0;i<256 && io->read()>=0;i++) {}
    radar_request(control,command,0x0f,request);
    io->write(request,sizeof request);
    uint32_t start=io->now_ms();
    while ((uint32_t)(io->now_ms()-start)<QUERY_TIMEOUT_MS) {
        int byte=io->read();
        if(byte<0){io->sleep_ms(1);continue;}
        uint8_t b=(uint8_t)byte;
        if(n==0 && b!=0x53) continue;
        if(n==1 && b!=0x59){n=(b==0x53)?1:0;continue;}
        buf[n++]=b;
        if(n==6){
            size_t len=((size_t)buf[4]<<8)|buf[5];
            if(len>FRAME_CAP){n=0;continue;}
            total=len+9;
        }
        if(n>=6 && n==total){
            size_t len=total-9;
            bool good=buf[total-3]==checksum(buf,total-3) &&
                      buf[total-2]==0x54 && buf[total-1]==0x43;
            if(good && len==1 && buf[2]==control && buf[3]==command){
                *value=buf[6];return true;
            }
            n=0;total=0;
        }
    }
    return false;
}
/* Purpose: Select and confirm sleep mode. Design: No assumption after mode set.
 * Workflow: Once on startup or retry; vendor mode-switch wait is ten seconds.
 * Data Handoff: true only after matching query confirms mode. */
bool radar_enable_sleep(const radar_io *io) {
    uint8_t mode=0, req[10];
    if(!radar_query(io,0x02,0xA8,&mode)) return false;
    if(mode==2) return true;
    radar_request(0x02,0x08,2,req);
    io->write(req,sizeof req);
    io->sleep_ms(10000);
    return radar_query(io,0x02,0xA8,&mode) && mode==2;
}
/* Purpose: Read current experimental rates. Design: Require confirmed sleep
 * mode and presence, reject sentinels, never substitute zero or old data.
 * Workflow: Called at configured sampling interval.
 * Data Handoff: Independent values or -1, with local completion timestamp. */
radar_sample radar_poll(const radar_io *io) {
    radar_sample s={.presence=-1,.heart_bpm=-1,.respiration_rpm=-1,.sleep_mode=false,.completed_ms=0};
    uint8_t v;
    s.sleep_mode=radar_query(io,0x02,0xA8,&v) && v==2;
    if(s.sleep_mode && radar_query(io,0x80,0x81,&v) && v<=1) s.presence=v;
    if(s.presence==1){
        if(radar_query(io,0x85,0x82,&v) && v>=60 && v<=100) s.heart_bpm=v;
        if(radar_query(io,0x81,0x82,&v) && v>=10 && v<=25) s.respiration_rpm=v;
    }
    s.completed_ms=io->now_ms();
    return s;
}
/* Purpose: Encode a versioned, bounded ASCII packet.
 * Design: -1 means unavailable, no identity or clinical assertion.
 * Workflow: Same payload on Arduino and Zephyr; callers reject truncation.
 * Data Handoff: byte count or -1; sequence and uptime are local to boot. */
int radar_format(char *out,size_t capacity,const radar_sample *s,uint32_t sequence){
    if(!out || !capacity || !s) return -1;
    int len=snprintf(out,capacity,"C1001/1,%lu,%lu,%u,%d,%d,%d",
        (unsigned long)sequence,(unsigned long)s->completed_ms,(unsigned)s->sleep_mode,
        s->presence,s->heart_bpm,s->respiration_rpm);
    return len>=0 && (size_t)len<capacity ? len : -1;
}
