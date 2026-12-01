# ESP32-Sand simulator

Compiles the real sketch for your PC, drives it with a script and records what it
draws. This is how the images of the main README are generated. It is also a quick
way to try changes to the automaton without flashing a board.

## Build and run

You need CMake and a C++17 compiler (Visual Studio, GCC or Clang). From the repository root:

```bash
bash tools/simulator/make_images.sh
```

This builds the simulator, runs it and writes:

- `docs/images/demo.gif`: one device, the hourglass draining, tilted, then turned over
- `docs/images/link.gif`: two devices in linked mode, top to top, pouring the sand from one into the other and back

To build and run it by hand:

```bash
cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release
tools/simulator/build/Release/sand_sim <output_folder>   # Visual Studio
tools/simulator/build/sand_sim <output_folder>           # GCC / Clang
```

## How it works

- `fake/Arduino.h` and `fake/M5Unified.h` provide just the API the sketch uses: a 135x240 display,
  an off-screen canvas, the IMU and buttons A and B. Time is simulated, so every run produces the
  same images.
- `main.cpp` includes `Sand.ino` as is and calls `setup()` and `loop()`. A script sets the tilt
  angle, converted to accelerometer readings, and each frame is drawn inside a sketch of the device
  rotated by that angle.
- There is no radio on the PC: `fake/SandLinkSim.cpp` replaces `SandLink.cpp` with a stub. The
  two-device demo runs two `SandGrid`s side by side and moves the grains between them with a queue,
  in the same way the sketch does with ESP-NOW.
- `GifWriter.h` is a minimal animated GIF encoder. Pixels that did not change are stored as
  transparent, which keeps the GIF small.
