# ESP32-Sand

A falling sand hourglass for the M5StickC Plus: tilt it and the sand flows. Put two of them top to top and the sand pours from one into the other over ESP-NOW.

<p align="center">
  <img src="docs/images/demo.gif" alt="Sand draining through the neck of an hourglass on an M5StickC Plus, sliding sideways when the device is tilted and flowing back when it is turned over" width="340">
  &nbsp;&nbsp;
  <img src="docs/images/link.gif" alt="Two M5StickC Plus top to top: sand pours from the upper one into the lower one, and back again when the pair is turned over" width="340">
</p>

<p align="center">
  <img alt="Platform: ESP32" src="https://img.shields.io/badge/platform-ESP32-E7352C">
  <img alt="Device: M5StickC Plus" src="https://img.shields.io/badge/device-M5StickC%20Plus-FF6A13">
  <img alt="Framework: Arduino" src="https://img.shields.io/badge/framework-Arduino-00979D">
  <img alt="License: AGPL-3.0" src="https://img.shields.io/badge/license-AGPL--3.0-blue">
</p>

Every pixel of the screen is a cell that holds nothing, a wall or a grain of sand. A few simple rules, applied to all the grains several times per frame, are enough to make the sand pile up, slide down slopes and run through the neck of the hourglass like the real thing. Gravity comes from the accelerometer, so the sand always falls towards the ground.

In linked mode each device is half an hourglass, open at the top. The grains that fall out of the neck are sent over ESP-NOW and enter the neck of the other device, so two Sticks held top to top work as one hourglass. There is nothing to pair: the grains are broadcast to any device running the sketch.

## Features

- Falling sand cellular automaton, about 6,000 grains on the StickC Plus. At 30 fps the hourglass empties in about 12 seconds.
- Gravity from the IMU, snapped to the 8 directions of the grid. Lying flat, the sand stays still.
- Hourglass walls computed from the screen size, so it fits any display.
- Linked mode: the sand travels between two devices over ESP-NOW broadcast, no MAC addresses to configure.
- The radio stays off until linked mode is used.
- A PC simulator that runs the same code and generates the images of this README.

## How it works

The grid is one byte per pixel: `EMPTY`, `WALL`, or `SAND` plus one of four shades that each grain keeps for its whole life.

On every step, each grain tries three moves, in this order:

1. **Straight** in the direction of gravity.
2. **Diagonally**, 45 degrees to one side or the other. Which diagonal goes first is random. Always trying the same one first makes every pile lean to that side.
3. If all three cells are taken, the grain stays.

That is all the physics. Since a grain can always slide diagonally off another one, piles settle at 45 degrees, and the walls of the hourglass are steeper than that so it empties completely.

Gravity is the accelerometer reading, rounded to the nearest of the 8 neighbours. The two diagonal moves are the neighbours at ±45 degrees of it, so when the device is tilted 45 degrees the main move is diagonal and the side moves are straight.

**Scan order.** The grid is updated in place, so the order in which the grains are visited matters. If gravity points down and the rows are visited from the top, a grain that moves down one row is visited again in the next row and falls all the way in a single step. The grid is therefore visited from the far end of gravity backwards: with gravity down, from the bottom row up. A grain always moves into a cell that has already been visited, so it moves at most once per step. When gravity is vertical, the direction along each row alternates on every step, so no side is favoured.

**Linked mode.** In the half hourglass layout the neck is open on the top edge. When the device is upside down, the grains that move past that edge are removed and their offset from the centre of the neck is sent over ESP-NOW, up to 64 per packet. The other device queues the offsets and drops each grain into its own neck, as close as possible to the same offset, mirrored because that device is upside down relative to the sender. Grains only enter while gravity points into the device, so they wait in the queue if it is upside down too.

## Hardware

| Device | Status | Notes |
|---|---|---|
| M5StickC Plus | ✅ tested on hardware | Main target, 135x240 |
| M5StickC Plus2 | 🟡 compiles, not tested on hardware | Same screen and IMU as the Plus |
| M5StickC | 🟡 compiles, not tested on hardware | 80x160. It can be linked to a StickC Plus |
| M5Stack CoreS3 | 🟡 compiles, not tested on hardware | Landscape screen. Tilt axes may not match |
| Boards without IMU (Cardputer...) | ❌ | The sand would never move |

It uses [M5Unified](https://github.com/m5stack/M5Unified), so the board is detected at run time and the same build runs on any of them.

## Controls

| Input | Action |
|---|---|
| Tilt | The sand falls towards the ground |
| Button A (front) | Refill: sand back in the top bulb (hourglass) or in the bulb (linked) |
| Button B (side) | Switch between the hourglass and the linked half hourglass |

The walls are blue in hourglass mode and teal in linked mode.

**Linking two devices.** Flash both, press B on both to enter linked mode, then hold them top to top with the screens facing you: one upright, the other upside down above it. The sand of the upper one pours into the lower one. Turn the pair over to send it back.

## Getting started (Arduino IDE)

1. **ESP32 core.** In *File → Preferences → Additional boards manager URLs* add
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`,
   then install **esp32** by Espressif Systems from *Tools → Board → Boards Manager*. Built with version 4.0.0. Linked mode needs version 3.0 or later.
2. **Libraries.** From *Sketch → Include Library → Manage Libraries*, install:
   - **M5Unified** by M5Stack, 0.3.1 or later
   - **M5GFX** by M5Stack, 0.3.1 or later (normally installed with M5Unified)
3. **Board.** *Tools → Board → esp32 → M5StickCPlus* (or `M5StickCPlus2`, `M5StickC`, `M5CoreS3`).
4. Open `Sand/Sand.ino`, select the port and upload.

With `arduino-cli`:

```bash
arduino-cli compile -b esp32:esp32:m5stack_stickc_plus Sand
arduino-cli upload  -b esp32:esp32:m5stack_stickc_plus -p <PORT> Sand
```

## Configuration

At the top of `Sand/Sand.ino`:

| Constant | Default | Meaning |
|---|---|---|
| `STEPS_PER_FRAME` | `3` | Automaton steps per frame. More = faster sand, more CPU |
| `FRAME_MS` | `33` | Frame time, ~30 fps |
| `HOURGLASS_FILL` | `0.6` | Fraction of the top bulb filled with sand |
| `LINKED_FILL` | `0.3` | Fraction of the half hourglass filled with sand |
| `MIN_TILT` | `0.3` | In g. Flatter than this, the sand stays still |
| `SAND_COLORS`, `*_WALL_COLOR` | | Colours |

The shape of the hourglass (neck width, length of the funnels) is set at the top of `Sand/SandGrid.cpp`.

## Simulator

`tools/simulator` compiles the real sketch for the PC against a minimal fake of M5Unified. A script there tilts the virtual device, and the output is recorded to GIF. To regenerate `docs/images` (needs CMake and a C++17 compiler):

```bash
bash tools/simulator/make_images.sh
```

See [tools/simulator/README.md](tools/simulator/README.md) for details.

## Project structure

```
Sand/
├── Sand.ino        setup() and loop(): IMU, buttons, drawing, frame timing
├── SandGrid.*      the cellular automaton and the hourglass layouts
└── SandLink.*      ESP-NOW broadcast of the grains that leave the neck
tools/simulator/    PC simulator that generates the README images
```

## License

[GNU Affero General Public License v3.0](LICENSE).

Made by [Luis Llamas](https://www.luisllamas.es).
