# TODO Jason

Things the automated runs cannot do or decide for you.

- [ ] **Enable CI:** `git mv docs/ci/compile.yml .github/workflows/compile.yml` and push. The claude-box token has no `workflow` scope, so it cannot do this itself. Afterwards check that the ESP32 job builds (NeoCat matrix library via git URL, ESP32 core 2.0.17).
- [ ] **Pong wiring:** the paddles moved from A4/A5 (= GPIO32/33, the matrix's LAT/OE) to GPIO34/39. If you still have the hardware, rewire the pots or tell me which pins you actually used.
- [ ] **Hardware test:** none of the changes have run on real hardware (Snake refactor, XY_Plotter fixes, Pong score text + AI mode, Spektrum peak markers). For Pong, check that the score text is readable and not too bright, and try `PLAYER2_AI = true`. For Snake (logic moved to `SnakeLogic.h`, new EEPROM high score): play a round, check that "HI <n>" appears after a reboot and that the border blinks on a new record. Flash and check if you still have the boards.
- [ ] **Licence:** the repo has no licence. Pick one (for example MIT) if others may reuse the code. Note that XY_Plotter's `drawPic` is "based on code by S. Böhning" (course material?), check whether you may publish that part.
- [ ] **Photos / GIFs:** a photo or short clip per project in its README would make the repo much more useful as a portfolio piece.
- [ ] **XY_Plotter "Zufälliges Raster":** the menu entry has never been implemented. Decide what it should draw, or remove it.
