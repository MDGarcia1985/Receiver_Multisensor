# ESP32 Multi-Sensor Hub v2.0.0

## C1001 / Heltec V3 experimental branch

New firmware targets for DFRobot C1001 and genuine Heltec WiFi LoRa 32 V3
(verify the reseller hardware before use). The legacy environmental receiver
remains available as `featheresp32`. The new radar target is experimental,
not a clinical or life-safety device.

- [Development plan and test gates](docs/C1001_PLAN.md)
- [YSL hardware profile and proposed bench wiring](hardware/README.md)
- [Native Zephyr application](zephyr/README.md)
- [Engineering decisions](DEVNOTES.md) and [verification log](TEST_LOG.md)
- [Annotation standard](docs/ANNOTATION_STANDARDS.md)

Arduino build (PlatformIO):

```sh
python tools/generate_hardware.py --check
pio run -e heltec_c1001
pio run -e heltec_c1001 -t upload
pio device monitor -b 115200
```

Default is UART-only. `heltec_c1001_rf` explicitly enables raw LoRa at the
project profile's 915 MHz configuration; verify antenna, region, and consent
first. RF packets are not encrypted or authenticated. Both backend targets
emit the same comma-delimited record:

```
C1001/1,sequence,uptime_ms,sleep_mode,presence,heart_bpm,respiration_rpm
```

Presence is 0 or 1 only when returned by the sensor; -1 is unavailable for
presence and rates. The rates are filtered only against the vendor's documented
measurement ranges, not medical thresholds. A new sample is computed every
cycle without reusing old data. A receiver must independently reject stale
records when no new packet arrives. No receiving gateway is included yet.

Host validation:

```sh
python -m unittest discover -s test/host -p 'test_*.py' -v
cc -std=c11 -Wall -Wextra -Werror -Iinclude src/radar_core.c test/host/radar_test.c -o /tmp/radar_test
/tmp/radar_test
```

Firmware builds and physical validation are pending (see TEST_LOG).
Legacy S3 I2C selection moves to GPIO4/5; classic ESP32 legacy DIO0 changes
from flash-related GPIO11 to GPIO27. Verify external legacy wiring and board
selection before use; this generic S3 profile is not the Heltec target.

---

A production-ready, modular sensor data collection and transmission system using FreeRTOS tasks for concurrent operations with professional logging and event-driven architecture.

## Features

- **Environmental Monitoring**: Temperature, humidity, and light level sensing
- **Distance Measurement**: Ultrasonic distance data via ESP-NOW peer communication
- **Wireless Transmission**: LoRa radio for long-range data transmission
- **Thread-Safe Design**: FreeRTOS tasks with mutex-protected sensor data access
- **Event-Driven Architecture**: Inter-task communication via FreeRTOS queues
- **Professional Logging**: Multi-level logging with telemetry abstraction
- **Interactive Control**: Serial command interface for configuration and monitoring
- **Hardware Portability**: Clean pin abstraction for different ESP32 variants

## Hardware Requirements

### Core Components
- ESP32 development board (ESP32 DevKit or ESP32-S3)
- LoRa module (SX1276/SX1278 compatible)
- TSL2561 light sensor
- HTU21D-F temperature/humidity sensor

### Pin Connections

#### ESP32 DevKit (Default)
```
I2C Sensors:
- SDA: GPIO 21
- SCL: GPIO 22

LoRa Module:
- SCK:  GPIO 18 (SCK)
- MISO: GPIO 19 (MISO)
- MOSI: GPIO 23 (MOSI)
- CS:   GPIO 12
- RST:  GPIO 13
- DIO0: GPIO 27
```

#### ESP32-S3
```
I2C Sensors:
- SDA: GPIO 4
- SCL: GPIO 5

LoRa Module:
- SCK:  GPIO 12
- MISO: GPIO 13
- MOSI: GPIO 11
- CS:   GPIO 10
- RST:  GPIO 9
- DIO0: GPIO 8
```

See `src/pins.h` for other board configurations.

## Software Architecture

### Modular Design
```
main.cpp              - System initialization and FreeRTOS task creation
├── GlobalContext     - Centralized state management
├── Sensors           - Environmental sensor interface
├── SensorDataAccess  - Thread-safe sensor data access layer
├── LoRaLink          - LoRa radio communication
├── NowLink           - ESP-NOW peer communication  
├── Config            - EEPROM configuration management
├── Commands          - Serial command interface
├── Tasks             - FreeRTOS task definitions
├── EventQueue        - Inter-task event communication
├── Logger            - Multi-level logging and telemetry
└── pins.h            - Hardware pin abstraction
```

### FreeRTOS Tasks
- **Sensor Task** (Priority 2): 1Hz environmental sensor sampling with event broadcasting
- **Communications Task** (Priority 1): Event-driven ESP-NOW/LoRa handling
- **Command Task** (Priority 1): Serial command processing with logging

### Event System
- **EVENT_SENSOR_DATA_READY**: Environmental sensors updated
- **EVENT_DISTANCE_UPDATED**: ESP-NOW distance received
- **EVENT_LORA_SEND_REQUEST**: Manual transmission request
- **EVENT_SYSTEM_ERROR**: Critical system errors

### Logging System
- **Multi-level filtering**: DEBUG, INFO, WARN, ERROR, CRITICAL
- **Structured telemetry**: Sensor data, system events, network events
- **Multi-sink support**: Serial console (network/storage ready for future)

## Installation

### Prerequisites
- PlatformIO IDE or Arduino IDE with ESP32 support
- Required libraries (see `platformio.ini`)

### Library Dependencies
```ini
lib_deps = 
    adafruit/Adafruit Unified Sensor
    adafruit/Adafruit HTU21DF Library
    adafruit/Adafruit TSL2561 Unified
    sandeepmistry/LoRa
    https://github.com/yoursunny/ESP32_NOW_Serial.git
```

### Build and Upload
```bash
# Using PlatformIO
pio run --target upload

# Using Arduino IDE
# Open main.cpp and upload to ESP32 board
```

## Configuration

### Board Selection
Edit `src/pins.h` to select your board:
```cpp
#define BOARD_ESP32_DEV     // Standard ESP32 DevKit
// #define BOARD_ESP32_S3   // ESP32-S3 variant
// #define BOARD_CUSTOM     // Custom pin configuration
```

### ESP-NOW Peer Setup
1. Connect to serial monitor (115200 baud)
2. Type `config` to enter MAC address configuration
3. Enter peer device MAC address in format: `AA:BB:CC:DD:EE:FF`
4. Configuration is saved to EEPROM

## Usage

### Serial Commands
- `config` - Configure ESP-NOW peer MAC address
- `status` - Show system status and sensor readings
- `sensors` - Read sensors immediately
- `send [hubName]` - Send LoRa packet (default hub: "Greenhouse")
- `lora` - Retry LoRa initialization
- `reset` - Restart device

### Data Format

#### LoRa Hub Creation
```
CH>Greenhouse:Temperature,Humidity,Lux,Distance:1,2,1,2
```

#### LoRa Data Transmission
```
PD>Greenhouse:25,65.5,1200,45.67,
```

#### ESP-NOW Distance Messages
```
DIST:45.67
```

## Thread Safety

All sensor data access is protected by FreeRTOS mutexes through dedicated access layer:

```cpp
// Thread-safe sensor data access
int temp;
float humidity, distance;
int lux;

// Atomic read of all sensor values
if (getAllSensorData(&temp, &humidity, &lux, &distance)) {
    // Use sensor data safely - all from same moment in time
}

// Individual sensor access
if (getSensorTemperature(&temp)) {
    logInfo("Temperature: %d°C", temp);
}

// Safe distance updates from ESP-NOW
setSensorDistance(45.67);
```

## Logging and Telemetry

```cpp
// Structured logging
logInfo("System started successfully");
logWarn("Sensor not detected - using default values");
logError("Communication failure - retrying");

// Telemetry data
logSensorData(temp, humidity, lux, distance);
logSystemEvent("LORA_INIT", "Radio ready for transmission");
logNetworkEvent("ESP-NOW", "CONNECTED", "Peer communication established");
```

## Extending the System

### Adding New Sensors
1. Add sensor initialization to `Sensors.cpp`
2. Update `SensorData` struct in `GlobalContext.h`
3. Add thread-safe access functions in `SensorDataAccess.cpp`
4. Add logging for sensor events
5. Create events for sensor state changes

### Adding New Communication Protocols
1. Create new module (e.g., `WiFiLink.cpp`)
2. Add task in `Tasks.cpp` with event handling
3. Update `main.cpp` initialization
4. Add protocol-specific events to `EventQueue.h`
5. Integrate with logging system

### Adding New Log Sinks
1. Add sink type to `LogSink` enum in `Logger.h`
2. Implement sink logic in `Logger.cpp`
3. Initialize sink in `initLogger()`

## Troubleshooting

### Common Issues
- **LoRa initialization fails**: Check wiring and pin definitions
- **Sensor readings are zero**: Verify I2C connections and sensor power
- **ESP-NOW not connecting**: Ensure correct peer MAC address configuration

### Debug Output
Enable verbose output by connecting to serial monitor at 115200 baud.

## License

This project is open source. See LICENSE file for details.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make changes following the existing code style
4. Add appropriate documentation
5. Submit a pull request

## Version History

- **v2.0.0** - Production release with event-driven architecture, professional logging, and enhanced thread safety
- **v1.0** - Initial release with FreeRTOS tasks and thread-safe sensor access
## Engineering records

- [Development plan](docs/C1001_PLAN.md)
- [DEVNOTES](DEVNOTES.md)
- [TEST_LOG](TEST_LOG.md)
- [Annotation standard](docs/ANNOTATION_STANDARDS.md), [DEVNOTES standard](docs/DEVNOTES_STANDARDS.md), [TEST_LOG standard](docs/TEST_LOG_STANDARDS.md) (from [Captain’s Log](https://github.com/MDGarcia1985/Captains_Log/tree/master/docs)).
