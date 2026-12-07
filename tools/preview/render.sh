#!/usr/bin/env bash
# Renders simulated preview images of the matrix projects into docs/images/.
# They are generated from the same logic headers as the sketches, with
# synthetic input - not photos of the real hardware.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
mkdir -p "$root/docs/images"
g++ -std=gnu++17 -Wall -Wextra -Werror -fsanitize=address,undefined \
  "$root/tools/preview/spectrum_preview.cpp" -o "$out/spectrum_preview"
for mode in channel level; do
  "$out/spectrum_preview" "$mode" >"$out/$mode.ppm"
  python3 -I "$root/tools/preview/ppm2png.py" "$out/$mode.ppm" \
    "$root/docs/images/spectrum-$mode.png"
  echo "wrote docs/images/spectrum-$mode.png"
done

# XY_Plotter: simulate the example picture step by step (same PlotterLogic.h).
g++ -std=gnu++17 -Wall -Wextra -Werror -fsanitize=address,undefined \
  "$root/tools/preview/plot_preview.cpp" -o "$out/plot_preview"
"$out/plot_preview" "$root/tools/svg2plot/examples/HOUSE.TXT" >"$out/house.ppm"
python3 -I "$root/tools/preview/ppm2png.py" --plain "$out/house.ppm" \
  "$root/docs/images/plotter-house.png"
echo "wrote docs/images/plotter-house.png"
