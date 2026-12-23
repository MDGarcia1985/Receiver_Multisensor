# C1001 / Heltec V3 development plan

**Goal:** Experimental contactless heart-rate and respiratory-rate telemetry with
a hardware configuration derived from YSL. No diagnostic, emergency, infant
safety, or clinical monitoring claims. Preserve the old environmental application.

## Architecture

- `hardware/project.json` + pinned YSL component snapshots → resolver →
  generated C header and Zephyr application overlay.
- `src/radar_core.c`: bounded vendor UART query/response, confirmed sleep mode,
  independent measurement validity, common versioned telemetry.
- `src/radar_arduino.cpp`: Arduino HardwareSerial and RadioLib SX1262 backend;
  separate PlatformIO target, legacy FreeRTOS application remains isolated.
- `zephyr/`: native Zephyr application with UART and LoRa device APIs, same
  shared C core. Native v4.4.0 board support; not Arduino compatibility mode.
- Legacy SX127x task/snapshot fixes remain separate from new single-owner radar
  node. The old ESP-NOW callback/peer lifecycle is an outstanding regression
  item, not a guaranteed working capability.

## Operations and gates

| Operation | Work | Required gate | Current state |
|---|---|---|---|
| 1 | Record standards, branch and baseline defects | T0 source review | Done |
| 2 | Resolve YSL snapshots and emit configuration | T0 parse, T1 resolver negative cases | Host tests executed |
| 3 | Repair legacy pin collisions, mutex ownership, radio retry serialization | T0 legacy compile; T1 concurrent smoke | Static repair; compile/runtime pending |
| 4 | Implement shared C1001 query and telemetry protocol | T0 strict C compile, T1 fake UART tests | Host tests executed |
| 5 | Arduino Heltec + native Zephyr adapters | T0 build both targets, T2 serial and RF bench | Implemented; builds/bench pending |
| 6 | Receiver and transport verification | T2 two-node frame decoding, gap detection, privacy/authentication review | Pending |
| 7 | Long-duration milestone | T3 regression, disconnect/reconnect, power cycle, stale records, controlled reference measurements | Pending |

## Bench sequence

1. Verify exact board and UART voltage compatibility; connect only radar and
   common ground. Keep RF disabled. Confirm boot, sleep-mode response, presence
   and experimental rate observations by serial.
2. Exercise no target, motion, unplugged sensor, malformed frames and restart;
   verify unavailable values are not interpreted as zero or normal.
3. For an adult consenting test subject, compare stationary observations with
   a reference instrument under varied placement. Do not use this as a medical
   device or substitute for established monitoring. Vendor ranges are device
   measurement limits, not clinical normal ranges.
4. Attach appropriate antenna, confirm region and radio settings; use explicit
   RF-enabled build only in an authorized private bench setting with synthetic
   or consenting test data. Confirm a second receiver matches frequency,
   bandwidth, SF, coding rate, CRC, sync word and preamble.
5. Receiver must detect lost packets, sequence reset and stale messages;
   sequence is boot-local, not secure identity. Raw LoRa is unauthenticated
   and unencrypted; real remote deployment requires authenticated encryption,
   provisioning, replay protection, a gateway/backhaul and receiver freshness
   policy. No Internet connectivity or Meshtastic integration is implied.
6. Run sustained test with loss/reboot scenarios and record actual results in
   TEST_LOG. Do not progress beyond a failed critical gate without a recorded
   decision. Staffed test only, not an unattended safety system.

## Deferred

- Build toolchains and physical devices not available in this execution
  environment. No firmware build or hardware function is claimed.
- Dedicated receive application, secure telemetry, Meshtastic, historical
  dashboard, remote access and Wi-Fi/ESP-NOW parity for Zephyr.
- Port existing environmental sensor, logging/EEPROM, and CLI feature set to
  Zephyr only after C1001 vertical slice is verified.
- Replace narrow generator with general YSL hardware resolver once available.
