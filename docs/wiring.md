# Wiring

All parts of a node share a common ground.

## Sender node (ESP #1): DHT22 → ESP32

| DHT22 module pin | ESP32 pin | Note |
|---|---|---|
| + | 3V3 | Supply 3.3 V (sensor accepts 3.3–5.5 V) |
| out | GPIO16 | Data line (`DHT_PIN 16`); pull-up on the module |
| − | GND | Common ground |

![Sender node](images/sender_node.jpg)

## Receiver node (ESP #2): I2C LCD → ESP32

| I2C backpack pin | ESP32 pin | Note |
|---|---|---|
| GND | GND | Common ground |
| VCC | VIN (5 V) | LCD is designed for 5 V (poor contrast at 3.3 V) |
| SDA | GPIO16 | `I2C_SDA 16` |
| SCL | GPIO17 | `I2C_SCL 17` |

![Receiver node](images/receiver_node.jpg)

## Pin notes

- GPIO6–11 are used by the internal flash and must not be used.
- GPIO34–39 are input-only.
- The ESP32 GPIO matrix allows I2C on almost any pins; GPIO16/17 were chosen instead of the default 21/22 for a cleaner layout.
- The ESP32 straddles the centre gap of the breadboard so that opposite pins are not shorted.
- If the LCD backlight is on but no text is visible, turn the contrast potentiometer on the backpack and check the address (0x27 or 0x3F) with an I2C scanner.
