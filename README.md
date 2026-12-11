# desk pomodoro clock

A custom pcb pomodoro timer and live desk clock using a 30 pin esp32 devkit v1 and a 16x2 i2c lcd, inside a 3d printed case. Made this to help me focus while studying.

## What it does
- **Pomodoro timer + live clock:** 25 min study / 5 min break timer with a progress bar on the 16x2 lcd, and live time synced over wifi using ntp.
- **3 buttons:** Start/pause, skip or switch mode, and reset.
- **Buzzer:** 12mm 5v passive buzzer that plays a short tune when a session ends.
- **Custom pcb (90x70mm):** 2 layer kicad board with the esp32 plugged into female headers on the back, and the lcd, buttons and buzzer on the front.
- **3d printed enclosure:** 2 part case made in fusion 360 (98x78x25mm) with a snug fit back lid and a usb cutout on the left side.

## Pictures

### Schematic
![](https://fabricate.hackclub-assets.com/712c4b26a1223e68ffb86a7307ab1ecab0687a31d0c63a9aaff7cca5ee4d8dcc/image-png/image.png)

### PCB
![](https://fabricate.hackclub-assets.com/14bc8348a4b5d3d8261d9ee500a02722510a75c1a2f4a49288ca01af8b00627e/image-png/image.png)
![](https://fabricate.hackclub-assets.com/3a6718fbbcd57ba7df8ac164ae257accd88f36aaceb4b12e62fe370425f5f8eb/image-png/image.png)

### 3D Enclosure
![](cad/enclosure-preview.jpg)

## Pinout (30 pin ESP32 DevKit V1)

| Component | Board Pin | ESP32 Pin | Notes |
| :--- | :--- | :--- | :--- |
| 16x2 I2C LCD (SDA) | `J3` Pin 3 | `GPIO 21` (`J1` Pin 5) | I2C SDA |
| 16x2 I2C LCD (SCL) | `J3` Pin 4 | `GPIO 22` (`J1` Pin 2) | I2C SCL |
| Start / Pause Button | `SW1` | `GPIO 25` (`J2` Pin 8) | Active low (`INPUT_PULLUP`) |
| Skip / Mode Button | `SW2` | `GPIO 26` (`J2` Pin 9) | Active low (`INPUT_PULLUP`) |
| Reset Button | `SW3` | `GPIO 27` (`J2` Pin 10) | Active low (`INPUT_PULLUP`) |
| Passive Buzzer | `BZ1` | `GPIO 33` (`J2` Pin 7) | Driven with `tone()` |
| Power | `J2` Pin 15 / `J3` Pin 2 | `VIN (+5V)` | From ESP32 USB |
| Ground | `J1` Pin 14 / `J2` Pin 14 | `GND` | Ground pour on both sides |

## Firmware

The Arduino code is in [firmware/pomodoro_clock/pomodoro_clock.ino](firmware/pomodoro_clock/pomodoro_clock.ino). This code has been fully made with the help of ai and not been tested on an esp right now.
