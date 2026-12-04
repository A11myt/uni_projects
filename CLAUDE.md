# uni_projects

Collection of small Arduino/ESP32 university projects (Snake, Pong,
Spektrum_Visualizer, XY_Plotter). One sketch per folder, `<Folder>/<Folder>.ino`
(Arduino IDE/arduino-cli require the names to match).

## Verify

```sh
tools/host-check/check.sh
```

- Must print `ok` for every sketch. It compiles with `g++ -Wall -Wextra -Werror`
  against stubs in `tools/host-check/stubs/` (syntax/type check only, no hardware).
- If a sketch uses a new Arduino or library function, add a stub for it.
- It also builds and runs `tools/host-check/tests/*_test.cpp` (with ASan/UBSan).
  Keep game/display logic that can be tested in Arduino-free headers next to
  the sketch (e.g. `Pong/PongLogic.h`) and add a test there.
- The real AVR/ESP32 build is prepared as a GitHub Actions workflow in
  `docs/ci/compile.yml` (the claude-box token cannot push to `.github/workflows/`).
  Once Jason has enabled it, check the Actions result on the PR.
- Hardware behaviour (wiring, timing, motors) cannot be tested here. Say so in the PR.

## Conventions

- Sketches need explicit forward declarations and globals declared before use,
  so they also build outside the Arduino IDE.
- Keep pin assignments in constants at the top of each sketch and in the
  project README's wiring table.
- XY_Plotter comments and LCD texts are in German, the rest in English.
