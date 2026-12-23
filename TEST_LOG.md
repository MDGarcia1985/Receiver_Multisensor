# TEST_LOG

Append-only evidence record under [TEST_LOG standards](docs/TEST_LOG_STANDARDS.md).

### TEST-2026-12-22-001 — Generated configuration and resolver

**Date:** 2026-12-22  
**Time:** 21:17 America/New_York  
**Tester:** Codex  
**Level:** T1  
**Result:** PASS

#### Scope

Pinned hardware and deterministic outputs

#### Files Under Validation

- hardware/
- tools/generate_hardware.py
- test/host/test_hardware.py
- generated/
- zephyr/app.overlay

#### Objective

Reject invalid wiring and changed catalog; generated files match.

#### Preconditions

Python 3; committed catalog snapshots.

#### Procedure

Run generator drift check, unittest discovery, Python byte compilation.

#### Expected Result

No drift/errors; invalid cases rejected.

#### Actual Result

Generator check and compilation exited zero; 2 unittest tests passed including 4 isolated mutations.

#### Evidence

`python tools/generate_hardware.py --check`; `python -m unittest discover -s test/host -p 'test_*.py'`; `python -m py_compile tools/generate_hardware.py test/host/test_hardware.py`.

#### Failures / Observations

Host checks only; device electrical properties not tested.

#### Related DEVNOTES

DEV-2026-12-22-001

#### Related Tests

None

#### Disposition

T0/T1 host scope complete; target compilation and board confirmation remain.

---

---

### TEST-2026-12-22-002 — Shared radar core compile and fake UART

**Date:** 2026-12-22  
**Time:** 21:17 America/New_York  
**Tester:** Codex  
**Level:** T1  
**Result:** PASS

#### Scope

Bounded core and frame telemetry

#### Files Under Validation

- include/radar_core.h
- src/radar_core.c
- test/host/radar_test.c

#### Objective

Validate framing, malformed input, timeout, wrap, resynchronization, mode, rates and serialization.

#### Preconditions

Host GCC; fake UART test fixtures.

#### Procedure

Compile with strict flags and run executable.

#### Expected Result

Executable succeeds and reports assertions passed.

#### Actual Result

PASS: framing, corruption, timeout/wrap, resync, mode, presence, rates, recovery and bounded serialization.

#### Evidence

`gcc -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude src/radar_core.c test/host/radar_test.c -o /tmp/radar_plain && /tmp/radar_plain`

#### Failures / Observations

Simulated bytes, not physical radar.

#### Related DEVNOTES

DEV-2026-12-22-002

#### Related Tests

None

#### Disposition

T0 and T1 for shared core complete; device validation pending.

---

---

### TEST-2026-12-22-003 — Sanitizer execution and sandbox limitation

**Date:** 2026-12-22  
**Time:** 21:17 America/New_York  
**Tester:** Codex  
**Level:** T1  
**Result:** PARTIAL

#### Scope

ASan/UBSan on radar core

#### Files Under Validation

- src/radar_core.c
- test/host/radar_test.c

#### Objective

Check for observable invalid memory/undefined behavior.

#### Preconditions

GCC sanitizer support; sandbox restricts ptrace.

#### Procedure

Initial sanitizer execution with defaults; rerun with leak detection disabled.

#### Expected Result

No sanitizer errors.

#### Actual Result

Initial LeakSanitizer execution blocked by ptrace; repeated ASan/UBSan run with detect_leaks=0 exited zero and reported all fake UART assertions passing.

#### Evidence

`gcc -std=c11 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -Iinclude src/radar_core.c test/host/radar_test.c -o /tmp/radar_asan`; `ASAN_OPTIONS=detect_leaks=0 /tmp/radar_asan`

#### Failures / Observations

Leak detection not verified; not embedded memory validation.

#### Related DEVNOTES

DEV-2026-12-22-002

#### Related Tests

TEST-2026-12-22-002

#### Disposition

ASan/UBSan subset passed; repeat with leak detection enabled in suitable environment.

---

---

### TEST-2026-12-22-004 — Legacy profile and context compile

**Date:** 2026-12-22  
**Time:** 21:17 America/New_York  
**Tester:** Codex  
**Level:** T0  
**Result:** STATIC_ONLY

#### Scope

Pin collision compile assertions and context type correctness

#### Files Under Validation

- include/pins.h
- include/GlobalContext.h
- src/GlobalContext.cpp
- test/host/legacy_pins.cpp

#### Objective

Check all three profile choices and obsolete member correction.

#### Preconditions

Host g++; stub Arduino.h providing stdint types; SPI constants in test.

#### Procedure

Compile and execute profile fixture for each macro; compile context against stub.

#### Expected Result

No compile errors for the three profiles or context.

#### Actual Result

All four host compile checks completed successfully.

#### Evidence

`g++ -std=c++11 -Wall -Wextra -Werror -D<profile> -Iinclude test/host/legacy_pins.cpp -o /tmp/pin_test` for BOARD_ESP32_DEV, BOARD_ESP32_S3, BOARD_CUSTOM; `g++ -std=c++11 -Wall -Wextra -Werror -I/tmp -Iinclude -c src/GlobalContext.cpp -o /tmp/global_context.o`.

#### Failures / Observations

Does not compile Arduino APIs or RTOS tasks; no actual wiring or concurrency evidence.

#### Related DEVNOTES

DEV-2026-12-22-003

#### Related Tests

None

#### Disposition

Legacy target build and task regression required.

---

---

### TEST-2026-12-22-005 — Embedded target builds

**Date:** 2026-12-22  
**Time:** 21:17 America/New_York  
**Tester:** Codex  
**Level:** T0  
**Result:** BLOCKED

#### Scope

Both Heltec targets and legacy Feather

#### Files Under Validation

- platformio.ini
- zephyr/
- src/
- include/

#### Objective

Compile against actual PlatformIO and Zephyr SDK dependencies.

#### Preconditions

PlatformIO, west, pinned Zephyr workspace and ESP32 toolchain required.

#### Procedure

Check availability with command -v pio and command -v west.

#### Expected Result

Both tools resolve and targets compile.

#### Actual Result

Neither tool resolved. Embedded builds not executed.

#### Evidence

`command -v pio`; `command -v west`; no paths returned.

#### Failures / Observations

No firmware images produced; all embedded adapters and touched legacy files remain target-build unverified.

#### Related DEVNOTES

DEV-2026-12-22-001, DEV-2026-12-22-002, DEV-2026-12-22-003, DEV-2026-12-22-004

#### Related Tests

TEST-2026-12-22-001, TEST-2026-12-22-002, TEST-2026-12-22-004

#### Disposition

Block release; run documented builds before flashing.

---

---

### TEST-2026-12-22-006 — Physical integration bench

**Date:** 2026-12-22  
**Time:** 21:17 America/New_York  
**Tester:** Codex  
**Level:** T2  
**Result:** NOT_EXECUTED

#### Scope

Radar UART, radio bench, receiver, original environmental node

#### Files Under Validation

- hardware/
- src/
- zephyr/
- docs/C1001_PLAN.md

#### Objective

Verify actual data flow, loss, invalid samples, board matching and radio reception.

#### Preconditions

Physical board, C1001, antennas, receiver, reference instrument and approved bench setup.

#### Procedure

No physical procedure executed; follow staged plan.

#### Expected Result

Actual observations and failure behavior documented.

#### Actual Result

Not executed.

#### Evidence

No hardware available.

#### Failures / Observations

Receiver/secure transport not implemented; do not treat as remote monitoring system.

#### Related DEVNOTES

DEV-2026-12-22-002, DEV-2026-12-22-003, DEV-2026-12-22-004

#### Related Tests

TEST-2026-12-22-005

#### Disposition

Block deployment.

---

---

### TEST-2026-12-22-007 — Long-duration milestone regression

**Date:** 2026-12-22  
**Time:** 21:17 America/New_York  
**Tester:** Codex  
**Level:** T3  
**Result:** NOT_EXECUTED

#### Scope

Full experimental system

#### Files Under Validation

- docs/C1001_PLAN.md

#### Objective

Verify disconnect, restart, loss, freshness and repeatability over sustained operation.

#### Preconditions

Completed T0–T2 and secure receiver design.

#### Procedure

Not executed.

#### Expected Result

Recorded sustained regression results and limitations.

#### Actual Result

No milestone test conducted.

#### Evidence

None.

#### Failures / Observations

Incomplete release gates.

#### Related DEVNOTES

DEV-2026-12-22-004

#### Related Tests

TEST-2026-12-22-006

#### Disposition

No unattended or clinical deployment.

---

---

