# Hardware Connections

These connections are transcribed from `src/circuit_connections.txt`, the pin definitions in `src/main2.cpp`, and the available circuit image at `../Circuit_Diagram.png`. The separate SVG file is empty. The project owner confirmed the actual hardware and firmware use a DHT11, but the image labels the module AM2302/DHT22. The diagram is retained unchanged; verify the physical module pinout before following its sensor wiring.

| Component | Component pin | ESP32-S3 connection | Connection details |
|---|---|---|---|
| ESP32-S3 N16R8 | USB | USB cable / PC | Used for programming and current USB power |
| MQ-5 module | VCC | 5 V / VBUS | As stated in the existing connection notes; verify module voltage and current |
| MQ-5 module | GND | GND | Common ground |
| MQ-5 module | AO | GPIO 4 | Existing notes specify a 1 kΩ + 2 kΩ voltage divider; check the divider node and measured voltage before connecting |
| MQ-5 module | DO | GPIO 5 | Existing notes specify a 1 kΩ + 2 kΩ voltage divider; check the divider node and measured voltage before connecting |
| HC-SR04 | VCC | 5 V / VBUS | As stated in the existing connection notes |
| HC-SR04 | GND | GND | Common ground |
| HC-SR04 | TRIG | GPIO 10 | Trigger output from ESP32-S3 |
| HC-SR04 | ECHO | GPIO 11 | Existing notes specify a 1 kΩ + 2 kΩ voltage divider; ECHO is a 5 V signal and must be level-shifted before reaching the ESP32-S3 input |
| DHT11 | VCC | 3.3 V | Existing notes; verify the voltage rating of the particular sensor/module |
| DHT11 | GND | GND | Common ground |
| DHT11 | DATA | GPIO 7 | Data signal; pull-up arrangement is not specified in the available project files and requires hardware verification |
| SSD1306 I2C OLED | VCC | 3.3 V | Existing notes; verify module rating |
| SSD1306 I2C OLED | GND | GND | Common ground |
| SSD1306 I2C OLED | SDA | GPIO 8 | I2C SDA |
| SSD1306 I2C OLED | SCL | GPIO 9 | I2C SCL |
| Active-low buzzer module | VCC | Module supply as previously wired | Exact supply voltage is not specified; verify the actual module and wiring |
| Active-low buzzer module | GND | GND | Common ground |
| Active-low buzzer module | I/O or SIG | GPIO 12 | Active-low control: LOW = ON, HIGH = OFF |

## Voltage-divider and safety notes

- The existing notes state that the MQ-5 AO, MQ-5 DO, and HC-SR04 ECHO lines use 1 kΩ and 2 kΩ resistors. They do not establish which resistor connects to the source, which connects to ground, or the exact junction. Confirm that topology against the actual circuit before use; do not infer it from the resistor values alone.
- The HC-SR04 ECHO output and any other 5 V signal connected to an ESP32-S3 GPIO input must be reduced to a safe input voltage. Verify the divider output with a meter; ESP32-S3 GPIOs are not 5 V tolerant.
- The MQ-5 analog output and digital output may also exceed the ESP32-S3 input range depending on the module. Keep their specified divider in place and verify the resulting voltage.
- All components connected to GPIOs must share a common ground with the ESP32-S3.
- The active buzzer supply, DHT11 pull-up, and exact divider arrangement require physical verification because the available files do not specify them.

## Firmware status

The pin definitions match `src/main2.cpp`. The firmware currently reads the HC-SR04 and DHT11. The MQ-5 read routine and its loop call are commented out, so the MQ-5 connections are documented hardware connections only; current firmware does not provide active gas monitoring.
