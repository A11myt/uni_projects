#!/usr/bin/env bash
# Host compile check for all sketches (see CLAUDE.md "Verify").
# Compiles each <Folder>/<Folder>.ino with g++ against tools/host-check/stubs.
# Catches syntax/type errors and undeclared identifiers; it does NOT run the
# real AVR/ESP32 toolchain - the CI template docs/ci/compile.yml does that.
# Afterwards it builds and runs the host unit tests in tools/host-check/tests.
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
exit $status
