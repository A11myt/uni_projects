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
