#!/usr/bin/env bash
# Render one frame of the native game without a display and write it to PNG.
#
#   app/tools/screenshot.sh out.png [frames] [zoom] [advance-seconds] [click]
#
#   frames           how many frames to simulate before the capture (default 3)
#   zoom             1..6, integer world magnification (default 1)
#   advance-seconds  fast-forward the simulation, e.g. 400 to reach winter
#   click            synthetic left click in 960x540 canvas coordinates, e.g. "248,363"
#
# Set RR_SCREENSHOT_LEVEL=0 to capture the main menu instead. Menu clicks use
# 960x540 canvas coordinates, e.g. "248,363" opens the world map and
# "248,427" opens the editor. Level 1 (default) still captures gameplay,
# 2 opens a blank editor and 3 the map ("476,262" launches Test Level).
#
# The game is built once if needed; SDL's dummy video driver keeps this headless
# so it also works on CI boxes without X11 or Wayland.
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"   # app/
out="${1:-/tmp/radiant-realms.png}"
frames="${2:-3}"
zoom="${3:-1}"
advance="${4:-0}"
click="${5:-}"

if [ ! -x "$here/build/radiant-realms" ]; then
  cmake -S "$here" -B "$here/build" -DCMAKE_BUILD_TYPE=Release >/dev/null
  cmake --build "$here/build" -j "$(nproc 2>/dev/null || echo 2)" >/dev/null
fi

env SDL_VIDEODRIVER=dummy \
    RR_SCREENSHOT="$out" \
    RR_SCREENSHOT_LEVEL="${RR_SCREENSHOT_LEVEL:-1}" \
    RR_SCREENSHOT_FRAMES="$frames" \
    RR_SCREENSHOT_ZOOM="$zoom" \
    RR_SCREENSHOT_ADVANCE="$advance" \
    ${click:+RR_SCREENSHOT_CLICK="$click"} \
    "$here/build/radiant-realms"
echo "wrote $out"
