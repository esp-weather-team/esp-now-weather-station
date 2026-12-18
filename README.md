# Wireless Temperature and Humidity Monitoring Station

Project S1 – Digital Manufacturing (L1, Faculty of Computer Science and Applied Mathematics, UFAR), academic year 2026-2027.

One ESP32 (the **sender**) reads a DHT22 (AM2302) sensor every 5 seconds and sends the values with **ESP-NOW**.
A second ESP32 (the **receiver**) validates each packet and shows temperature and humidity on a 16×2 I2C LCD.
No Wi-Fi router or Internet connection is needed.

![Architecture](docs/images/architecture.png)

## Team

| Member | Role |
|---|---|
| Garik Khojyan | Sensor node developer (sender firmware) |
| Vahe Khachatryan | Display node developer (receiver firmware) |
| Gevorg Lalayan | Wireless communication (ESP-NOW) |
| Ruben Baltyan | Hardware assembly and wiring |
| Alen Gevorgyan | Research, testing and documentation |

## Repository structure

```
esp-now-weather-station/
├── README.md                                   how to wire, upload and use
├── firmware/
│   ├── esp32_sender/esp32_sender.ino           ESP #1: DHT22 + ESP-NOW sender
│   └── esp32_receiver_lcd/esp32_receiver_lcd.ino  ESP #2: ESP-NOW receiver + I2C LCD
└── docs/
    ├── wiring.md                               wiring tables of both nodes
    └── images/                                 diagrams and photos
```

## Hardware

- 2 × ESP32 DevKit (ESP-WROOM-32)
- DHT22 / AM2302 module (pull-up resistor on the module)
- LCD 1602 with PCF8574 I2C backpack (address 0x27 or 0x3F)
- Breadboards, jumper wires, USB cables

Wiring: see [docs/wiring.md](docs/wiring.md).

## How to build and run

1. Install the Arduino IDE, the Espressif **esp32** board package (core 2.x or 3.x) and the libraries
   **DHT sensor library** (Adafruit, with **Adafruit Unified Sensor**) and **LiquidCrystal_I2C**.
2. Select the board **ESP32 Dev Module** and the correct COM port.
3. Upload `firmware/esp32_receiver_lcd` to the board with the LCD. Open the Serial Monitor at **115200 baud**
   and copy the line `Receiver MAC: …`.
4. Paste that MAC address into `receiverMac[]` in `firmware/esp32_sender/esp32_sender.ino`
   and upload it to the board with the DHT22.
5. Power both boards. After about 5 seconds the LCD shows the values and the sender prints
   `-> received by ESP #2`. If uploading fails with "Failed to connect", hold the **BOOT** button during upload.

## What the display shows

| LCD line 1 / line 2 | Meaning |
|---|---|
| `ESP-NOW receiver` / `Waiting data...` | Receiver started, waiting for the first packet |
| `Temp: 25.4°C` / `Hum:  39.6 %` | Normal operation, refreshed every 5 s |
| `DHT22 error!` / `Check sensor` | Radio link works, sensor reading failed |
| (last temperature) / `!! No signal !!` | No packet for 15 s (sender off, out of range, wrong channel/MAC) |
| `ESP-NOW receiver` / `ESP-NOW ERROR!` | Radio could not be initialized – restart the board |

## Data packet (14 bytes, packed)

| Field | Type | Bytes | Meaning |
|---|---|---|---|
| sensorId | uint8_t | 1 | Sensor node ID (1) |
| status | uint8_t | 1 | 0 = OK, 1 = DHT22 read error |
| counter | uint32_t | 4 | Sequence number (reveals lost packets) |
| temperature | float | 4 | °C |
| humidity | float | 4 | %RH |

The struct **must be identical** on both boards. If it is not, the receiver prints
`packet with wrong size X (expected 14)`.

## Known limitations / future work

- The receiver does not filter by `sensorId` yet (one sensor node only).
- The I2C pull-ups on the backpack go to 5 V; a logic level shifter is the correct long-term solution.
- Planned: buzzer alarm, several sensor nodes, data logging, battery operation, PCB and 3D-printed enclosure.
