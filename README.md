# Kero: Desktop Companion Robot (Firmware)

**[Project site](https://kero-agent.github.io/kero-pet/)** · [Web console](https://kero-agent.github.io/kero-pet-firmware/) · [Getting started](guide/getting-started.md) · [Commands](guide/commands.md) · [Hardware](https://github.com/Kero-Agent/kero-pet-hardware)

Firmware for the main board of **Kero**, a small 3D-printed desktop companion robot. The main board is an ESP32-S3 (ESP32-S3-WROOM-1-N16R8: 16 MB flash, 8 MB PSRAM); the mechanical design is in [kero-pet-hardware](https://github.com/Kero-Agent/kero-pet-hardware).

This is a **bring-up and debug firmware**. Every hardware module starts on its own and has its own set of serial commands, so the main board and the power board can be checked one piece at a time. A module that is missing or broken (no power board, no display, no camera) does not stop the others from starting.

**Status:** builds; not yet verified on real hardware.

## Web console

**<https://kero-agent.github.io/kero-pet-firmware/>**

A web page that talks to the robot over USB (Web Serial, desktop Chrome or Edge). It has a panel for every module, a serial console, a showcase page with a model of the robot, preset moves and a joystick, and can **flash the latest firmware straight from the browser**, with no tools to install. Other browsers get a simulated robot. See [Web console](guide/web-console.md).

## Modules

| Module | Hardware | Commands |
|---|---|---|
| `board` | pin map, main I²C bus | `i2c` |
| `pca9685` | PWM controller on the power board | `pca` |
| `servo` | 6 servos on PCA9685 channels 0–5, settings kept in flash | `servo` |
| `motor` | 2 gear motors through a DRV8833 | `motor` |
| `battery` | battery voltage | `bat` |
| `imu` | LSM6DS3TR-C | `imu` |
| `audio` | MAX98357A amplifier and ICS-43434 microphone | `spk`, `mic` |
| `display` | 360 × 360 round QSPI display, animated face, pictures | `lcd`, `face`, `img` |
| `cam` | GC2145 camera | `cam`, `preview` |
| `shell` | USB debug command line | `status`, `init`, `sys`, `log`, `reboot` |

## Quick start

```bash
pio run -t upload      # build and flash over USB (Type-C on the power board)
pio device monitor     # open the command line, then type: help
```

Or skip the toolchain and use **Flash latest firmware** in the [web console](https://kero-agent.github.io/kero-pet-firmware/). Building with ESP-IDF, configuration and the recommended power-up order are in [Getting started](guide/getting-started.md).

## Documentation

| Guide | What's in it |
|---|---|
| [Getting started](guide/getting-started.md) | flashing from the browser, building with PlatformIO or ESP-IDF, configuration, first power-up |
| [Command reference](guide/commands.md) | every serial command, module by module |
| [Display](guide/display.md) | the default face, showing your own pictures, fixing a bad picture |
| [Web console](guide/web-console.md) | the browser-based debug console: using it, flashing from it, developing it |
| [Code structure](guide/architecture.md) | directory layout, how modules are built and started |
| [Hardware notes](guide/hardware-notes.md) | board constraints the firmware has to live with |

## Not done yet

- Touch and an LVGL user interface.
- Wi-Fi / Bluetooth.
- Keeping the IMU gyro offset and the PCA9685 clock correction across reboots (servo settings are already kept in flash).

## Repository contents

| Path | Contents |
|---|---|
| [`main/`](main) | application: start-up, module table, face, preview, picture upload |
| [`components/`](components) | one component per hardware module, each with its own commands |
| [`guide/`](guide) | the documentation listed above |
| [`docs/`](docs) | the web console, published with GitHub Pages |
| [`tools/`](tools) | face preview on a PC, firmware publishing for the web console |

## Related repositories

| Repository | Contents |
|---|---|
| [kero-pet-hardware](https://github.com/Kero-Agent/kero-pet-hardware) | printable mechanical hardware: STL files, bill of materials, assembly guide |
| [kero-pet](https://github.com/Kero-Agent/kero-pet) | the [project site](https://kero-agent.github.io/kero-pet/), which brings hardware and firmware together |
