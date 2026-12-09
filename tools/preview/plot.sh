#!/usr/bin/env bash
# Preview of an XY_Plotter picture file before drawing it.
# Usage: tools/preview/plot.sh PICTURE.TXT OUT.png [width height]
# Prints points, strokes, invalid lines and an estimated drawing time.
set -euo pipefail
if [[ $# -ne 2 && $# -ne 4 ]]; then
  echo "usage: $0 PICTURE.TXT OUT.png [width height]" >&2
  exit 2
fi
root="$(cd "$(dirname "$0")/../.." && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
g++ -std=gnu++17 -O2 -Wall -Wextra "$root/tools/preview/plot_preview.cpp" -o "$out/plot_preview"
"$out/plot_preview" "$1" "${@:3}" >"$out/plot.ppm"
python3 -I "$root/tools/preview/ppm2png.py" --plain "$out/plot.ppm" "$2"
echo "wrote $2"
