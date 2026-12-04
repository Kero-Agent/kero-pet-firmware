# Display: faces, pictures and troubleshooting

[Guide index](README.md) · [Getting started](getting-started.md) · [Commands](commands.md) · **Display** · [Web console](web-console.md) · [Code structure](architecture.md) · [Hardware notes](hardware-notes.md)

---

The face is a 360 × 360 round QSPI panel with an ST77916 controller.

## The default face

Once the display has started, it shows a face that blinks and moves its eyes. `lcd test`, `lcd fill`, `lcd rect`, `preview` and uploaded pictures pause the face; type `face` to bring it back.

To look at the face without flashing the board, draw it on your computer with [`tools/face_preview.c`](../tools/face_preview.c) (instructions at the top of the file). The drawing code in `main/face_render.c` does not depend on the hardware.

## Showing your own picture

1. Open the **Debug** (调试) page of the [web console](web-console.md) and go to the **Display** (屏幕) panel.
2. Click **Choose image…** (选择图片…); you can zoom and drag it into place.
3. Click **Send to display** (发送到屏幕).

The picture is cropped to 360 × 360 and appears line by line from top to bottom. It is only kept in memory, so after a restart the face comes back. **Restore face** (恢复表情) in the same panel switches back at any time, and `img show` shows the last picture again.

## Init sequences

Stripes, garbage, or a lit backlight with no picture usually mean that the panel's init sequence does not match this panel. The firmware includes three ST77916 sequences:

- `lcd seq` lists them; `lcd seq <n>` switches to one and re-initialises the panel. The **Display** panel in the web console has the same choice as a drop-down. You can try them one by one without flashing again.
- The current panel (**WLK1804RCTP-14P**) works with sequence **2** (the JC3636W518 V2 sequence), which is the default at start-up. The sequence that comes with the `esp_lcd_st77916` component shows no picture on this panel.
- For a different panel, change the initial value of `s_variant` in [`components/display/display_panel_st77916.c`](../components/display/display_panel_st77916.c). If the seller supplies a sequence of their own, add it as another table in the same file.
- For a panel with a different controller chip, add a new `display_panel_xxx.c`.

## Finding a bad data line

If the picture is striped but `lcd invert 1` changes it, commands reach the panel and the problem is in the image data:

- `lcd lines` draws six colour bands: white, black, D0 (dark blue), D1 (dark green), D2 (green) and D3 (magenta). The band that looks wrong points to the data line to check.
- `lcd clk 1` lowers the QSPI clock to 1 MHz, to rule out interference from long jumper wires.

## A display plugged in after start-up

Type `init display` to send the init sequence again. The panel cannot be read back, so `status` shows the display as ok even when no panel is connected.

## Not supported yet

The display's reset pin and the touch reset are not wired to a GPIO, so the panel can only be reset in software. There is no driver for the touch controller yet; use `i2c scan` to find its address. See also [Hardware notes](hardware-notes.md).

---

Next: [Web console →](web-console.md)
