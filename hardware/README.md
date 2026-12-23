# Project hardware resolution

The authoritative component definitions are maintained in
[ysl_component_library](https://github.com/MDGarcia1985/ysl_component_library/tree/01eb0078939d499f6d45e8ffb530fbef1cd0f161).
The two unmodified JSON mirrors in `catalog/` are pinned source snapshots from
that commit, CC BY 4.0, Michael Garcia and contributors. See the upstream
[license](https://github.com/MDGarcia1985/ysl_component_library/blob/01eb0078939d499f6d45e8ffb530fbef1cd0f161/LICENSE.md).
They are not application-authored hardware claims. Their paths and source
locators can be traced using component IDs; the lock captures exact SHA-256.

`project.json` contains project-specific choices (GPIO allocation, radio
configuration and sampling period). `tools/generate_hardware.py` reads the
locked component data, rejects unsupported mappings or pin conflicts, and
writes the Arduino header and Zephyr devicetree overlay. It is a narrow
project resolver, not the general YSL compiler. Do not manually edit generated
files. To revise the hardware library version, review source changes, update
the two immutable snapshots and lock together, regenerate and rerun tests.

## Proposed bench connections (verify before applying power)

| C1001 signal | Heltec V3 allocation | Purpose |
|---|---|---|
| VIN | Regulated 5 V supply | Vendor specifies 5 V, ≤100 mA |
| GND | Common ground | UART reference |
| TX | GPIO4 (controller RX) | Radar reply |
| RX | GPIO5 (controller TX) | Radar request |
| IO1/IO2 | Unconnected | Not needed for sleep-mode UART |

The sensor UART electrical thresholds are unknown in the catalog; verify
both directions with the exact module, use appropriate level translation if
needed, and do not infer 5 V tolerance from its supply. The purchased reseller
board is not established to be identical to Heltec V3. Confirm actual board
revision, RF band, header labels, and voltage before wiring or RF operation.
Use a suitable 915 MHz antenna before enabling transmission; observe applicable
regional limits. Default firmware does not transmit RF.

The native Zephyr v4.4.0 board devicetree uses the same SX1262 pin mapping;
its driver owns the SPI bus and TCXO/RF switch, while the generated overlay
sets the radar UART. Arduino uses the generated radio and UART pins;
TCXO 1.8 V and DIO2 RF switch configuration are sourced from the pinned
[Zephyr board DTS](https://github.com/zephyrproject-rtos/zephyr/blob/v4.4.0/boards/heltec/heltec_wifi_lora32_v3/heltec_wifi_lora32_v3_procpu.dts).
This is not independent electrical verification.
