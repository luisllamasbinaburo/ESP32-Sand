#!/usr/bin/env bash
# Regenerates docs/images from the simulator. Run from the repository root.
# Needs CMake and a C++17 compiler.
set -euo pipefail

cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release

SIM=tools/simulator/build/Release/sand_sim     # Visual Studio
[ -x "$SIM" ] || [ -x "$SIM.exe" ] || SIM=tools/simulator/build/sand_sim

"$SIM" docs/images
ls -l docs/images
