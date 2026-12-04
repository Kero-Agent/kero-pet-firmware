# Code structure

[Guide index](README.md) · [Getting started](getting-started.md) · [Commands](commands.md) · [Display](display.md) · [Web console](web-console.md) · **Code structure** · [Hardware notes](hardware-notes.md)

---

## Layout

```
main/
  app_main.c        entry point: start the modules, then the debug command line
  app_modules.c     module table (order, dependencies, the status / init commands)
  app_preview.c     preview command: camera picture on the display
  app_face.c        default screen: a face that blinks and moves its eyes (face command)
  face_render.c     drawing code for the face; no hardware dependency, also builds on a PC
  app_image.c       img command: receive a picture from the PC and show it
  Kconfig.projbuild configuration menu "Kero robot": module switches and parameters
components/
  board/     pin map board.h (every pin is defined here and only here), main I2C bus, i2c command
  pca9685/   driver for the PCA9685 on the power board
  servo/     6 servos (PCA9685 channels 0–5)
  motor/     2 motors (DRV8833: PWM from GPIO45/46, direction from PCA9685 channels 6/7)
  battery/   battery voltage (GPIO1, 1/2 divider)
  imu/       LSM6DS3TR-C
  audio/     MAX98357A amplifier + ICS-43434 microphone (sharing one I2S port)
  display/   360×360 QSPI display + backlight
  cam/       GC2145 camera (API prefix kcam_, to avoid the cam_init already in the camera library)
  shell/     USB debug command line
guide/       this documentation
docs/        the web console, published with GitHub Pages (see web-console.md)
tools/
  face_preview.c       draws the face to an image on a PC, to see it without flashing
  publish_firmware.py  publishes the built firmware to docs/firmware/ for flashing from the web page
```

## Modules

Every module in `components/` has the same structure:

- `include/xxx.h`: the public interface: `xxx_init()`, `xxx_is_ready()` and the module's functions.
- `xxx.c`: the implementation. Its log tag is the module name.
- `xxx_cmd.c`: the module's debug commands, kept apart from the functional code.

## Start-up

`main/app_modules.c` holds a table of modules. They start in table order, and a module comes after the one it needs: `servo` and `motor` need `pca9685`, which needs `i2c`, as does `imu`. A module whose dependency failed is skipped, and a module that fails does not stop the ones after it. `status` reports the result of each; `init <module>` retries one.

Each module except `i2c` can be turned off in **menuconfig → Kero robot**.

## Hardware board

The main board is an **ESP32-S3-WROOM-1-N16R8** (16 MB flash, 8 MB octal PSRAM). All pins are in [`components/board/include/board.h`](../components/board/include/board.h); the constraints that come with them are in [Hardware notes](hardware-notes.md).

---

Next: [Hardware notes →](hardware-notes.md)
