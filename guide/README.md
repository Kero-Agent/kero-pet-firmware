# Kero firmware guide

Documentation for the Kero main board firmware. For a short introduction, see the [repository README](../README.md); for the whole project (hardware, firmware and web console), see the [project site](https://kero-agent.github.io/kero-pet/).

## Using the firmware

| Guide | What's in it |
|---|---|
| [Getting started](getting-started.md) | flashing from the browser, building with PlatformIO or ESP-IDF, configuration, first power-up |
| [Command reference](commands.md) | every serial command, module by module |
| [Display](display.md) | the default face, showing your own pictures, fixing a bad picture |
| [Web console](web-console.md) | the browser-based debug console: using it, flashing from it, developing it |

## Working on the firmware

| Guide | What's in it |
|---|---|
| [Code structure](architecture.md) | directory layout, how modules are built and started |
| [Hardware notes](hardware-notes.md) | board constraints the firmware has to live with |

## Editing these docs

- One topic per file; the repository README only introduces the project and links here.
- `docs/` is **not** documentation: it is the web console, published with GitHub Pages. Markdown docs go in `guide/`.
- Each page starts with the same navigation line. When adding a page, add it to that line on every page and to the tables above.
- When a command changes, update [commands.md](commands.md) together with the command's `print_usage()` / `.help` text.
