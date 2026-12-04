# Web console

[Guide index](README.md) · [Getting started](getting-started.md) · [Commands](commands.md) · [Display](display.md) · **Web console** · [Code structure](architecture.md) · [Hardware notes](hardware-notes.md)

---

**Open it: <https://kero-agent.github.io/kero-pet-firmware/>**

The web console is a web page that needs no installation. It lives in [`docs/`](../docs) and has two pages:

- **Debug** (调试): one panel per module (servos, motors, IMU, battery, sound, display, camera, I²C) and a serial console at the bottom.
- **Showcase** (展示): a model of the robot. Drag its joints, play preset moves, drive the chassis with a joystick, change faces and play sounds.

> The console's interface is currently in Chinese. Below, each button is named in English with its on-screen label in brackets, for example **Flash latest firmware** (烧录最新固件).

The page talks to the [command line](commands.md) through the browser's Web Serial API, so the firmware needs no changes for it. It needs **desktop Chrome or Edge**. Other browsers can only use **Simulation** (模拟) mode, where the robot on the page is simulated; this is useful for looking at the interface.

## Using it

- **Close `pio device monitor` before connecting.** A serial port can only be used by one program at a time.
- **Servo channels** default to CH0 neck α, CH1 neck β, CH2 left shoulder, CH3 left elbow, CH4 right shoulder, CH5 right elbow. You can change them on the Debug page; the calibration values are kept in the browser and written to the robot when it connects.

## Flashing firmware from the browser

On the Debug page, the **System** (系统) card on the left has **Firmware update** (固件更新) below **Reboot firmware** (重启固件):

- **Flash latest firmware** (烧录最新固件) writes the firmware that comes with the web page (`docs/firmware/`) to the robot. No development tools are needed.
- **Flash local firmware.bin…** (烧录本地 firmware.bin…) replaces only the application, for trying a build you just made.

After flashing, the robot restarts and the page reconnects. If it cannot connect, hold **BOOT**, press **RST** once, release **BOOT**, and click again.

## Not possible in the console yet

- A live camera view: the firmware reports only the average colour of each frame (`cam snap` sends single pictures).
- Showing the face chosen on the Showcase page on the real display: the robot only has the default blinking face and uploaded pictures.
- A wireless connection.

## Developing the console

### Running it locally

```bash
cd docs && python -m http.server 8000
```

Then open <http://localhost:8000>. Opening `index.html` by double-clicking does not work.

### Self-test

```bash
node docs/tests/selftest.js
```

This needs neither a browser nor hardware. [`.github/workflows/web-test.yml`](../.github/workflows/web-test.yml) runs it automatically when `docs/` changes.

### Publishing

GitHub Pages publishes the `docs/` folder of the `main` branch directly: repository **Settings → Pages → Source: Deploy from a branch**, branch `main`, folder `/docs`. `docs/.nojekyll` makes GitHub publish the files as they are, without Jekyll.

### Caching

GitHub Pages lets browsers cache files for 10 minutes. Each time the page loads, it adds a timestamp parameter to its own scripts (the import map in `index.html`), and firmware files are fetched by checksum. So after a push, a normal reload gets the new version, and a new page never runs with old scripts or a new manifest with old firmware. **When adding a module to `js/`, add its name to the list in `index.html`.**

### Publishing new firmware to the console

After `pio run`, run:

```bash
python3 tools/publish_firmware.py
```

It copies the three `.bin` files and the manifest `manifest.json` into `docs/firmware/`; commit and push, and the web page serves the new version. Commit the source first, then publish: the manifest records the commit the firmware was built from.

### Code structure

| File | Role |
|---|---|
| `js/app.js` | entry point: top bar, switching pages, connection handling |
| `js/link.js` | command queue and serial port |
| `js/robot.js` | wraps the commands as functions and parses their output |
| `js/sim.js` | the simulated robot |
| `js/debug.js` / `js/showcase.js` | the two pages |
| `js/pet.js` | the robot model |
| `js/picture.js` | converting and uploading pictures |
| `js/download.js` | binary data from the robot (microphone recordings, camera pictures) |
| `js/chart.js` | small line charts |
| `js/flash.js` | firmware flashing, using Espressif's esptool-js in `vendor/esptool-js/` |

**When the output format of a firmware command changes,** update its parser in `robot.js` and the simulator in `sim.js` to match.

---

Next: [Code structure →](architecture.md)
