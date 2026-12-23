# Native Zephyr backend

Use Zephyr **v4.4.0** and a Zephyr-supported ESP32 toolchain. The upstream
[Heltec board](https://github.com/zephyrproject-rtos/zephyr/tree/v4.4.0/boards/heltec/heltec_wifi_lora32_v3)
provides onboard SX1262, console and pinctrl definitions. Follow the
[Zephyr setup guide](https://docs.zephyrproject.org/latest/develop/getting_started/index.html)
and install the Espressif dependencies and blobs required by the board.

From the receiver repository root in an activated west workspace:

```sh
python tools/generate_hardware.py --check
west build -p always -b heltec_wifi_lora32_v3/esp32s3/procpu zephyr -d build/zephyr-c1001
west flash -d build/zephyr-c1001
```

Serial-only by default. For a controlled RF bench test after connecting antenna
and verifying the board and frequency:

```sh
west build -p always -b heltec_wifi_lora32_v3/esp32s3/procpu zephyr -d build/zephyr-c1001-rf -- -DEXTRA_CONF_FILE=rf.conf
```

Native Zephyr uses the generated radar UART overlay and the board's existing
`lora0` node, not Arduino or RadioLib. Device-tree control-pin assertions
check the selected board against the generated YSL profile. The shared core
does not depend on FreeRTOS, Arduino, or Zephyr. Actual target compilation and
bench tests are pending. Experimental payload is unencrypted if RF is enabled.

## VS Code

The workspace recommends [IDE for Zephyr](https://marketplace.visualstudio.com/items?itemName=mylonics.zephyr-ide) alongside PlatformIO. Install it if desired, register the existing west workspace and select this directory as the Zephyr application. Use the same Heltec board target and optional RF configuration as the command-line instructions. The recommendation does not install the SDK or extension automatically.
