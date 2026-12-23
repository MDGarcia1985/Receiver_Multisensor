# DEVNOTES

Append-only engineering journal. Adopted [Captain's Log standards](https://github.com/MDGarcia1985/Captains_Log/tree/master/docs); local [standard](docs/DEVNOTES_STANDARDS.md).

### DEV-2026-12-22-001 — YSL-backed configuration and dual firmware

**Date:** 2026-12-22  
**Time:** 21:17 America/New_York  
**Engineer:** Codex  
**Status:** IMPLEMENTED  
**Type:** DECISION

#### Problem

Hardware identity and board-specific wiring must not be duplicated as undocumented facts; user approved native Zephyr alongside Arduino.

#### Context and Constraints

YSL snapshots are pinned and attributed; project-specific pin assignments are implementation choices, not catalog facts. Exact supplier board revision is unverified.

#### Solutions Considered

Hard-coded firmware definitions; Zephyr-only migration; shared core with generated board settings and two adapters.

#### Trade-offs

Two SDKs need independent builds; generation improves consistency but resolver is intentionally narrow.

#### Final Outcome

Pinned catalogs and a project binding generate both firmware configurations. Existing environmental target remains separate.

#### Implementation Impact

hardware/, tools/generate_hardware.py, generated/, zephyr/, platformio.ini

#### Verification Required

T0 generated artifact check; T1 mutation tests; T2 target wiring and SDK validation.

#### Related Records

- DEVNOTES: None
- Tests: TEST-2026-12-22-001, TEST-2026-12-22-005
- Source: hardware/README.md; docs/C1001_PLAN.md

#### Next Steps

Confirm board revision and electrical levels; run target builds.

#### Deferred Decisions

General YSL resolver integration when available.

---

---

### DEV-2026-12-22-002 — C1001 UART protocol and experimental measurement transport

**Date:** 2026-12-22  
**Time:** 21:17 America/New_York  
**Engineer:** Codex  
**Status:** IMPLEMENTED  
**Type:** DECISION

#### Problem

Need portable sensor acquisition without stale or fabricated values.

#### Context and Constraints

Vendor protocol; rate measurement restricted to vendor measurement ranges, not clinical normal ranges. Raw radio is neither encrypted nor authenticated.

#### Solutions Considered

Vendor Arduino library only; portable bounded parser with sequential query-response and native transports.

#### Trade-offs

Sequential polling limits throughput; explicit invalid values avoid false reassurance; opt-in radio prevents unintended transmission.

#### Final Outcome

Shared C core, confirmed sleep mode, presence and rate validity, boot-local sequence/versioned frames, RF disabled by default.

#### Implementation Impact

include/radar_core.h; src/radar_core.c; src/radar_arduino.cpp; zephyr/src/main.c

#### Verification Required

T0 strict C build; T1 framed input and error cases; T2 adult consenting bench; T3 fault regression.

#### Related Records

- DEVNOTES: DEV-2026-12-22-001
- Tests: TEST-2026-12-22-002, TEST-2026-12-22-003, TEST-2026-12-22-005
- Source: src/radar_core.c; zephyr/README.md

#### Next Steps

Build target firmware; validate real UART and data; implement receiver and secure transport before real remote use.

#### Deferred Decisions

No Meshtastic, clinical, safety or unattended monitoring functionality in this slice.

---

---

### DEV-2026-12-22-003 — Legacy pin, task and radio defects

**Date:** 2026-12-22  
**Time:** 21:17 America/New_York  
**Engineer:** Codex  
**Status:** IMPLEMENTED  
**Type:** DECISION

#### Problem

Legacy GPIO11 flash collision, ESP32-S3 I2C/radio overlap, recursive acquisition of sensor mutex during LoRa write, unsynchronized radio retries, endless Wi-Fi association wait, obsolete context member.

#### Context and Constraints

Retain environmental app and original license; revised pin profiles require physical rewiring confirmation. Full legacy SDK unavailable.

#### Solutions Considered

Leave untouched; rewrite full legacy app; focused corrections preserving public architecture.

#### Trade-offs

Legacy wiring changes; atomic flags and single communications owner reduce contention but do not prove all concurrency behavior.

#### Final Outcome

Pin guards, explicit SPI, one snapshot lock, success-dependent TX completion, serialized radio retry, bounded ESP-NOW init path and corrected context initialization.

#### Implementation Impact

include/pins.h; include/GlobalContext.h; include/EventQueue.h; src/Tasks.cpp; src/Commands.cpp; src/NowLink.cpp; src/LoRaLink.cpp; src/GlobalContext.cpp

#### Verification Required

T0 target build; T1 profile/context host checks and real task regression; T2 original hardware.

#### Related Records

- DEVNOTES: None
- Tests: TEST-2026-12-22-004, TEST-2026-12-22-005
- Source: Affected legacy sources and annotations.

#### Next Steps

Verify legacy build and task behavior. Confirm changed GPIO wiring.

#### Deferred Decisions

ESP-NOW receive callback registration and peer lifecycle remain unresolved; no claim of working ESP-NOW receive.

---

---

### DEV-2026-12-22-004 — Release gates and unavailable build hardware

**Date:** 2026-12-22  
**Time:** 21:17 America/New_York  
**Engineer:** Codex  
**Status:** BLOCKED  
**Type:** OBSERVATION

#### Problem

Target SDKs and physical hardware are unavailable in current execution environment.

#### Context and Constraints

Host compiler available; PlatformIO and west absent. Remote telemetry has no secure receiving path yet.

#### Solutions Considered

Stop all implementation; publish isolated development branch for review with explicit incomplete verification.

#### Trade-offs

Publishing a draft permits inspection but not deployment; user/maintainer must complete target and hardware verification before relying on it.

#### Final Outcome

Development branch is not release-ready. No hardware or target-build success claimed.

#### Implementation Impact

docs/C1001_PLAN.md; TEST_LOG.md; README.md

#### Verification Required

T0 real firmware builds remain blocked; T2/T3 unexecuted.

#### Related Records

- DEVNOTES: DEV-2026-12-22-001, DEV-2026-12-22-002, DEV-2026-12-22-003
- Tests: TEST-2026-12-22-005, TEST-2026-12-22-006
- Source: platformio.ini; zephyr/; hardware/README.md

#### Next Steps

Maintainer installs toolchains, verifies electrical interface and conducts staged bench tests.

#### Deferred Decisions

Secure gateway, receiver, remote reach, validation and long-duration deployment deferred.

---

---

