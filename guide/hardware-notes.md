# Hardware notes

[Guide index](README.md) · [Getting started](getting-started.md) · [Commands](commands.md) · [Display](display.md) · [Web console](web-console.md) · [Code structure](architecture.md) · **Hardware notes**

---

Things about the main board and the power board that the firmware has to live with.

- **The console only works over USB.** GPIO43/44 (formerly UART0) are the backlight and the microphone data line on this board; `sdkconfig.defaults` already sets this up. Switching the console back to UART gives a build error.
- **The backlight flashes at power-up:** the chip's ROM prints its start-up messages on GPIO43, and the firmware cannot turn that off.
- **GPIO45/46 are strapping pins** and must be low at power-up; the firmware does not enable pull-ups on them.
- **The motors are not symmetrical in their two directions.** Each motor has only one PWM line, so forward is "drive / coast" and reverse is "drive / brake": at the same low speed value, reverse is stronger. See [`motor.h`](../components/motor/include/motor.h).
- **Display:** neither the reset pin nor the touch reset is wired to a GPIO, so the panel can only be reset in software. There is no touch driver yet; use `i2c scan` to find the touch controller's address.
- **Display init sequence:** the sequence in the `esp_lcd_st77916` component shows no picture on this panel, so the firmware uses the JC3636W518 V2 sequence by default (`lcd seq 2`). For another panel with the same chip, try the sequences with `lcd seq`, or add the seller's sequence to [`components/display/display_panel_st77916.c`](../components/display/display_panel_st77916.c); for a different chip, add a new `display_panel_xxx.c`. More in [Display](display.md).
- **Camera:** PWDN is tied low and RESET only has a power-on reset, so the firmware cannot power-cycle the camera. The GC2145 has no JPEG output; it delivers QVGA RGB565.
- **The PCA9685's internal clock is off by a few percent.** If the servo angles are wrong, measure the pulse width with an oscilloscope and correct it with `pca osc <actual frequency in Hz>`.

---

[← Back to the guide index](README.md)
