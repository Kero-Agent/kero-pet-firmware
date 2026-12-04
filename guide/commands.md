# Command reference

[Guide index](README.md) · [Getting started](getting-started.md) · **Commands** · [Display](display.md) · [Web console](web-console.md) · [Code structure](architecture.md) · [Hardware notes](hardware-notes.md)

---

After start-up the serial terminal shows the `kero>` prompt. `help` lists every command, and most commands print their full usage when given no arguments or a wrong one. The [web console](web-console.md) sends the same commands, so everything here also works from its built-in console.

## System

| Command | What it does |
|---|---|
| `status` | whether each module started |
| `init <module\|all>` | start a module again, for example after plugging in the power board. Modules: `i2c`, `battery`, `pca9685`, `servo`, `motor`, `imu`, `audio`, `display`, `camera` |
| `sys` | chip, uptime, reset reason, memory |
| `log <tag\|*> <level>` | set the log level of one module or all of them; levels `none`, `error`, `warn`, `info`, `debug`, `verbose`. Example: `log servo debug` |
| `reboot` | restart |

## Bus and power board

| Command | What it does |
|---|---|
| `i2c scan` | scan the main I²C bus |
| `i2c r <addr> <reg> [count]` / `i2c w <addr> <reg> <value>` | read / write registers |
| `bat [count] [interval_ms]` | battery voltage |
| `pca` | state of every PCA9685 channel |
| `pca freq <hz>` / `duty <ch> <0..4096>` / `us <ch> <us>` / `level <ch> <0\|1>` / `off` | drive the PCA9685 directly |
| `pca osc <hz>` | correct the PCA9685's internal oscillator frequency (see [hardware notes](hardware-notes.md)) |

## Servos

Six servos, ids 0–5, on PCA9685 channels 0–5 (connectors J4–J9 on the power board). Servos start released and only move when commanded. **Settings are kept in flash** and survive a reset.

| Command | What it does |
|---|---|
| `servo` | state of every servo |
| `servo <id\|all> <deg>` | move to an angle |
| `servo us <id> <us>` | raw pulse width, for calibration |
| `servo off [id]` | release one servo, or all of them |
| `servo sweep <id> [from to]` | sweep slowly there and back once |
| `servo center <id>` | make the position it holds now its middle (90° on a 180° servo) |
| `servo type <id> angle [travel_deg]` | a servo that goes to an angle (travel 180, 270 …) |
| `servo type <id> spin [stop_us] [full_us]` | a continuous-rotation servo |
| `servo spin <id> <-100..100> [ms]` | turn a continuous-rotation servo for a while; it stops by itself (default 300 ms), 0 stops it |
| `servo cal <id> <min_us> <max_us> [trim_us]` | pulse widths at both ends of the travel, plus trim |
| `servo limit <id> <min_deg> <max_deg>` | software end stops, to protect the mechanism |
| `servo invert <id> <0\|1>` | mirror the direction |

## Motors

| Command | What it does |
|---|---|
| `motor` | current speeds |
| `motor <a\|b\|both> <-100..100> [ms]` | set the speed, optionally stopping after `ms` |
| `motor stop` / `motor brake` | coast / brake both motors |
| `motor wdt <ms>` | stop automatically when no command arrives for `ms` (0 = off) |
| `motor invert <a\|b> <0\|1>` | swap forward and reverse |

## IMU

| Command | What it does |
|---|---|
| `imu [count] [interval_ms]` | acceleration, angular rate, temperature |
| `imu cal` | gyro zero offset; keep the robot still |

## Sound

| Command | What it does |
|---|---|
| `spk tone <hz> [ms]` | play a tone |
| `spk scale` | play a scale |
| `spk song star` / `spk song jingle` | play *Twinkle, Twinkle, Little Star* / *Jingle Bells* |
| `spk stop` | stop |
| `spk vol <0..100>` | volume |
| `mic level [count] [window_ms]` | microphone level |
| `mic echo [ms]` | record a clip and play it back |
| `mic rec [ms]` | record a clip and send it to the web console for playback |
| `mic gain <0..8>` | microphone gain |

## Display

More on faces, pictures and fixing a bad picture in [Display](display.md).

| Command | What it does |
|---|---|
| `lcd` | state |
| `lcd bl <0..100>` | backlight |
| `lcd test` | colour bars, grey ramp, orientation marks |
| `lcd fill <colour\|rrggbb>` | fill the whole screen |
| `lcd rect <x> <y> <w> <h> <colour>` | draw a rectangle |
| `lcd lines` | one colour band per data line, to find a broken wire |
| `lcd clk [mhz]` | show / change the QSPI clock (1–80 MHz) |
| `lcd seq [n]` | list the panel init sequences / switch to one |
| `lcd invert <0\|1>` | colour inversion |
| `lcd mirror <x:0\|1> <y:0\|1>` | mirror the picture |
| `lcd on` / `lcd off` | panel output |
| `face` / `face off` | bring back the default blinking face / stop it and clear the screen |
| `img show` | show the last uploaded picture again (pictures are uploaded from the web console; it uses `img recv`) |

## Camera

| Command | What it does |
|---|---|
| `cam` | sensor ID |
| `cam shot [count]` | grab frames; prints size, mean colour and frame rate |
| `cam snap [1\|2\|4]` | take one picture and send it to the web console (optionally every 2nd / 4th pixel) |
| `cam probe` | look for the sensor when start-up failed |
| `cam flip <h> <v>` | flip the picture |
| `cam reg <reg> [value]` | read / write a sensor register |
| `preview [seconds]` | show the camera picture on the display |

---

Next: [Display →](display.md)
