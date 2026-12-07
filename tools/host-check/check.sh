#!/usr/bin/env bash
# Host compile check for all sketches (see CLAUDE.md "Verify").
# Compiles each <Folder>/<Folder>.ino with g++ against tools/host-check/stubs.
# Catches syntax/type errors and undeclared identifiers; it does NOT run the
# real AVR/ESP32 toolchain - the CI template docs/ci/compile.yml does that.
# Afterwards it builds and runs the host unit tests in tools/host-check/tests
# and the Python tests of tools/svg2plot.
set -euo pipefail
shopt -s nullglob
root="$(cd "$(dirname "$0")/../.." && pwd)"
stubs="$root/tools/host-check/stubs"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
status=0
for dir in "$root"/*/; do
  name="$(basename "$dir")"
  sketch="$dir$name.ino"
  [[ -f "$sketch" ]] || continue
  if g++ -std=gnu++17 -Wall -Wextra -Werror -Wno-unused-parameter -I"$stubs" \
      -include Arduino.h -x c++ "$sketch" -x c++ "$root/tools/host-check/runtime.cpp" \
      -o "$out/$name" 2>"$out/$name.log"; then
    echo "ok    $name"
  else
    echo "FAIL  $name"; sed 's/^/      /' "$out/$name.log" | head -40
    status=1
  fi
done

# Host unit tests for the hardware-independent logic headers
# (tools/host-check/tests/*_test.cpp), built with sanitizers.
for test in "$root"/tools/host-check/tests/*_test.cpp; do
  name="test:$(basename "$test" .cpp)"
  bin="$out/$(basename "$test" .cpp)"
  if g++ -std=gnu++17 -Wall -Wextra -Werror -g -fsanitize=address,undefined \
        -fno-sanitize-recover=all "$test" -o "$bin" 2>"$bin.log" \
      && "$bin" >"$bin.run" 2>&1; then
    echo "ok    $name"
  else
    echo "FAIL  $name"; cat "$bin.log" "$bin.run" 2>/dev/null | sed 's/^/      /' | head -40
    status=1
  fi
done

# The preview renderer (tools/preview) uses the same logic headers; make sure
# it still builds and produces a valid image.
if g++ -std=gnu++17 -Wall -Wextra -Werror "$root/tools/preview/spectrum_preview.cpp" \
      -o "$out/spectrum_preview" 2>"$out/preview.log" \
    && "$out/spectrum_preview" level >"$out/preview.ppm" \
    && head -c 2 "$out/preview.ppm" | grep -q P6; then
  echo "ok    preview:spectrum"
else
  echo "FAIL  preview:spectrum"; sed 's/^/      /' "$out/preview.log" | head -40
  status=1
fi

# The plotter preview simulates the example picture with PlotterLogic.h; it
# must read every line of it (no invalid lines) and produce an image.
if g++ -std=gnu++17 -Wall -Wextra -Werror -fsanitize=address,undefined \
      "$root/tools/preview/plot_preview.cpp" -o "$out/plot_preview" 2>"$out/plot.log" \
    && "$out/plot_preview" "$root/tools/svg2plot/examples/HOUSE.TXT" \
      >"$out/plot.ppm" 2>>"$out/plot.log" \
    && grep -q ", 0 invalid lines" "$out/plot.log" \
    && head -c 2 "$out/plot.ppm" | grep -q P6; then
  echo "ok    preview:plotter"
else
  echo "FAIL  preview:plotter"; sed 's/^/      /' "$out/plot.log" | head -40
  status=1
fi

# Tests for the SVG -> XY_Plotter converter (Python stdlib only).
if command -v python3 >/dev/null; then
  if python3 -I "$root/tools/svg2plot/test_svg2plot.py" >"$out/svg2plot.log" 2>&1; then
    echo "ok    test:svg2plot"
  else
    echo "FAIL  test:svg2plot"; sed 's/^/      /' "$out/svg2plot.log" | head -40
    status=1
  fi
else
  echo "skip  test:svg2plot (no python3)"
fi
exit $status
