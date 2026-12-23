/*
 * File: include/radar_core.h
 * Purpose: Platform-neutral experimental C1001 query and telemetry contract.
 * Contributors: Michael Garcia and Codex; contact: repository issue tracker.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Related decisions: DEV-2026-12-22-002
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Purpose: Inject platform UART and monotonic clock.
 * Design: read returns -1 when empty, write emits a complete buffer.
 * Workflow: One owner calls radar_poll; no concurrent requests.
 * Data Handoff: Transport returns bytes and monotonic milliseconds. */
typedef struct {
    int (*read)(void);
    void (*write)(const uint8_t *, size_t);
    uint32_t (*now_ms)(void);
    void (*sleep_ms)(uint32_t);
} radar_io;
/* Purpose: Preserve independent measurement validity.
 * Design: No cached rate survives an invalid or failed cycle.
 * Workflow: One sample per poll. Data Handoff: Signed -1 denotes unavailable,
 * 0/1 presence is only accepted from a valid frame; rates are per minute. */
typedef struct {
    int presence;
    int heart_bpm;
    int respiration_rpm;
    bool sleep_mode;
    uint32_t completed_ms;
} radar_sample;
void radar_request(uint8_t control, uint8_t command, uint8_t value, uint8_t out[10]);
bool radar_query(const radar_io *io, uint8_t control, uint8_t command, uint8_t *value);
bool radar_enable_sleep(const radar_io *io);
radar_sample radar_poll(const radar_io *io);
int radar_format(char *out, size_t capacity, const radar_sample *sample, uint32_t sequence);
#ifdef __cplusplus
}
#endif
