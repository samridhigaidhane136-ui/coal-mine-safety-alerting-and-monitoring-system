# Coal Mine Safety Alerting and Monitoring System

An ESP32-S3-based educational prototype for monitoring distance, temperature, and humidity, with a locally hosted web dashboard and buzzer alerts. The project is intended for learning and demonstration only.

> **Safety notice:** This is not a certified industrial or mine-safety system. Do not rely on it for life safety, and never test it in an underground mine or an explosive or flammable atmosphere.

## Project overview

The firmware runs on an ESP32-S3 N16R8 development board. It reads a DHT11 and an HC-SR04, updates an SSD1306 OLED, manages buzzer alerts, and serves a dashboard and JSON status endpoint over Wi-Fi.

The project also includes an MQ-5 module, but its sensor-reading routine and call are currently commented out in the firmware. Gas readings and gas alerts therefore are **not active** in this version.

## Problem statement

This prototype demonstrates how an embedded board can collect environmental and proximity readings, display system status locally, and expose readings through a browser-based interface. It is not designed or validated for real mine conditions.

## Objectives

- Read temperature and humidity from a DHT11.
- Measure distance with an HC-SR04.
- Show device status on an SSD1306 OLED and a local web dashboard.
- Demonstrate threshold-based alerts using a buzzer.
- Keep the working PlatformIO target on `src/main2.cpp`.

## Hardware components

- ESP32-S3 N16R8 development board
- MQ-5 gas sensor module (not currently read by the firmware)
- DHT11 temperature and humidity sensor
- HC-SR04 ultrasonic sensor
- 0.96-inch SSD1306 I2C OLED
- Three-pin active-low buzzer module
- Breadboard and jumper wires
- USB cable for programming and the current power supply
- 1 kΩ and 2 kΩ resistors, as listed for the voltage dividers in the existing connection notes

## Software and tools

- Visual Studio Code
- PlatformIO IDE extension
- PlatformIO Espressif32 platform
- Arduino framework
- C++
- PlatformIO-managed libraries listed in `platformio.ini` (DHT, Adafruit GFX, SSD1306, Unified Sensor, and BusIO)

## System architecture

```text
DHT11 ─────────┐
HC-SR04 ───────┼──> ESP32-S3 ───> SSD1306 OLED
MQ-5 ──────────┤        │
Buzzer <───────┘        └── Wi-Fi HTTP server ──> Browser dashboard
```

The MQ-5 path is shown as hardware only: the current firmware does not sample it.

## Working principle and current features

- HC-SR04 distance is sampled approximately every 100 ms. The object alert threshold is 10 cm or closer.
- DHT11 temperature and humidity are sampled approximately every 2.5 seconds. The current warning thresholds are above 30 °C and above 30% humidity.
- The OLED is updated by the firmware when available.
- The buzzer is active-low. The firmware uses alert patterns, including a pulsed heartbeat-style pattern for the object alert.
- The ESP32 serves the dashboard at `/` and JSON data at `/api/status`.
- The dashboard requests live data approximately every 700 ms and displays distance, temperature, humidity, gas state, alert state, and buzzer state.
- MQ-5 acquisition is commented out, so its values remain inactive in this firmware and must not be treated as gas monitoring.

## Circuit diagram

![Circuit diagram](Circuit_Diagram.png)

The diagram is included from `Circuit_Diagram.png`. The actual hardware and firmware use a DHT11 (confirmed by the project owner), but the image labels the module AM2302/DHT22. The supplied diagram is retained unchanged; verify the sensor pinout against the actual hardware rather than relying on that mismatched label. The unused `Circuit_Diagram.svg` and `src/circuit_diagram.png` files are empty and excluded.

## Hardware connections

See [docs/HARDWARE_CONNECTIONS.md](docs/HARDWARE_CONNECTIONS.md) for the connection table, resistor notes, and items that need physical verification. The original source notes remain at `src/circuit_connections.txt`.

## Power supply

The current setup is powered over USB from the computer/USB source. The connection notes list 5 V/VBUS for MQ-5 and HC-SR04 VCC, 3.3 V for the DHT11 and OLED, and the buzzer supply as “as previously wired.” Confirm the specific board and module voltage ratings and available current before connecting hardware. No external battery is connected to the working circuit.

## Installation requirements

1. Install Visual Studio Code.
2. Install the PlatformIO IDE extension.
3. Connect the ESP32-S3 board over USB.
4. Allow PlatformIO to install the Espressif32 platform and libraries declared in `platformio.ini`.

## Open and build in PlatformIO

1. Open this project folder in Visual Studio Code.
2. Open PlatformIO Home and select **Open Project**, or open the folder containing `platformio.ini`.
3. Review the board and memory settings in `platformio.ini`.
4. Before using the ESP32 access point, replace the AP password placeholder in your local `src/main2.cpp` with a unique password. Do not commit the real password.
5. In PlatformIO, run **Build** for the `esp32-s3-n16r8` environment.

The project configuration explicitly selects `src/main2.cpp` using `build_src_filter`; `src/main1.cpp` is not the primary or configured firmware target.

## Upload firmware

1. Connect the ESP32-S3 over USB and select the correct serial/upload port in PlatformIO if needed.
2. Use PlatformIO **Upload** for the `esp32-s3-n16r8` environment.
3. Open the PlatformIO Serial Monitor at 115200 baud to check startup messages and the dashboard address.

## Wi-Fi and dashboard access

The current configuration forces access-point mode (`FORCE_AP_MODE = true`) and enables AP fallback. After startup, connect a phone or computer to the ESP32 network named `CoalMine-Monitor` using the unique password you set locally. The configured AP address is `192.168.4.1`; open `http://192.168.4.1/` in a browser on the connected device.

The firmware also contains a router/client mode, but it is not selected by the current `FORCE_AP_MODE` setting. If you deliberately enable router mode, configure the local SSID and password in the firmware without committing them. The connected IP is printed to the serial monitor.

## API

`GET /api/status` returns JSON with the current distance, temperature, humidity, gas state/raw value, alert flags, buzzer state, configured limits, Wi-Fi mode, IP address, and uptime. Invalid sensor readings are represented as `null`. Because MQ-5 sampling is disabled, gas fields do not represent live sensor readings.

## Repository structure

```text
.
├── .gitignore
├── Circuit_Diagram.png
├── README.md
├── platformio.ini
├── docs/
│   └── HARDWARE_CONNECTIONS.md
└── src/
    ├── circuit_connections.txt
    ├── dashboard_html.h
    └── main2.cpp
```

The PlatformIO build output and local editor settings are excluded. Other unused legacy/template files in the workspace are also excluded from the prepared repository; they are not deleted from the workspace.

## Troubleshooting

- **Cannot find the dashboard:** Confirm the device booted into AP mode, connect to its Wi-Fi network, and use the IP printed in the serial monitor (normally `192.168.4.1` in AP mode).
- **Build fails:** Confirm PlatformIO has finished installing the platform and `lib_deps`; rebuild the `esp32-s3-n16r8` environment.
- **OLED is blank:** Check 3.3 V, GND, SDA on GPIO 8, SCL on GPIO 9, and the configured I2C address (`0x3C`; the firmware startup message also mentions `0x3D`).
- **Distance or DHT values are missing:** Check wiring and module voltage requirements. The firmware marks repeated invalid reads as unavailable.
- **No gas alert:** MQ-5 sampling is intentionally inactive in the current source; do not treat the prototype as a gas detector.
- **Access point does not start:** Check the locally configured AP password and serial startup messages.

## Limitations

- Educational prototype only; no certification or safety validation.
- MQ-5 sampling is currently disabled in firmware.
- MQ-5 raw analog data is not calibrated to a gas concentration or ppm value.
- The HC-SR04 provides a single directional distance reading, not 360-degree detection.
- The wiring notes do not fully establish voltage-divider topology or the buzzer module's supply voltage; verify the physical build.
- The supplied diagram labels an AM2302/DHT22, while the confirmed hardware and firmware use a DHT11; verify the wiring against the actual module.

## Future improvements

- Re-enable and validate MQ-5 sampling, warm-up, and alert handling before describing gas detection as functional.
- Verify and document divider wiring and module voltages against the actual assembled circuit.
- Replace the diagram with an accurate DHT11 depiction if the project owner chooses to provide a revised export.
- Test sensor behavior and failure handling under controlled, non-hazardous conditions.
- Consider calibration, logging, and authenticated network access for future educational iterations.

## Project status

Prototype firmware and dashboard are present. The PlatformIO configuration selects `main2.cpp`. Gas sensor acquisition is disabled, and the included diagram's DHT22 label does not match the confirmed DHT11 hardware/firmware. This project is not suitable for operational safety use.

## License

No license has been selected or included. Ask the project owner to choose a license before public distribution; without a license, standard copyright restrictions apply.

## Team Members

This project was developed collaboratively by:

- Samridhi Gaidhane – Project development and integration
- Aditi Sharma – Hardware connections and circuit design
- Astha Pal – Testing and documentation

We worked together on the design, implementation, and testing of the Coal Mine Safety Alerting and Monitoring System.
