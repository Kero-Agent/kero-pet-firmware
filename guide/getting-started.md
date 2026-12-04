# Getting started

[Guide index](README.md) · **Getting started** · [Commands](commands.md) · [Display](display.md) · [Web console](web-console.md) · [Code structure](architecture.md) · [Hardware notes](hardware-notes.md)

---

## The quickest way: flash from the browser

You do not need any development tools to put the latest firmware on the robot:

1. Connect the robot over USB (the Type-C port on the power board).
2. Open the [web console](https://kero-agent.github.io/kero-pet-firmware/) in desktop Chrome or Edge.
3. On the **Debug** (调试) page, find **Firmware update** (固件更新) in the **System** (系统) card and click **Flash latest firmware** (烧录最新固件).

Details are in [Web console → Flashing firmware from the browser](web-console.md#flashing-firmware-from-the-browser).

## Building from source

### PlatformIO

Verified with the `espressif32` platform 8.0.0, which corresponds to ESP-IDF 6.1.

| Command | What it does |
|---|---|
| `pio run` | build |
| `pio run -t upload` | flash (USB to the Type-C port on the power board) |
| `pio device monitor` | open the command line |
| `pio run -t menuconfig` | configuration menu → **Kero robot** |

### ESP-IDF

ESP-IDF 5.3 or later works directly:

```bash
idf.py set-target esp32s3 && idf.py build flash monitor
```

### If the serial port is not found

On the first flash, the board may not show up as a serial port. Hold **BOOT**, press **RST** once, release **BOOT**, and flash again.

## Configuration

`pio run -t menuconfig` (or `idf.py menuconfig`) has a **Kero robot** menu:

- **Module switches:** battery, PCA9685, servos, motors, IMU, audio, display and camera can each be turned off. Servos and motors need the PCA9685.
- **Parameters:** audio sample rate, LCD QSPI clock, LCD colour inversion, backlight polarity and start-up brightness, camera XCLK.

## First power-up

After start-up the serial terminal shows the `kero>` prompt. Type `help` to list every command; the [command reference](commands.md) explains them.

Bring the hardware up one piece at a time, in this order:

1. **Main board only** (powered over USB through the power board, power switch off): `status`, `sys`, `i2c scan`. You should see 0x6A (IMU), and 0x40 as well if the power board is connected.
2. `imu 10`, `bat` (with the switch off, a battery reading near 0 is normal).
3. `spk tone 1000 300`, `mic level`.
4. `lcd bl 50` to check that the backlight responds; `lcd test` for colour bars.
5. `cam shot 10`, then `preview`.
6. **Turn the power switch on:** `bat`, then `servo 0 90` and `servo sweep 0`, testing one servo at a time; `motor a 30 500`.

A module that is not connected or fails does not stop the others. Plug it in and retry it with `init <module>`, for example `init display`.

---

Next: [Command reference →](commands.md)
