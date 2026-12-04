# Roadmap

Milestones describe observable behavior, not merely code presence.

## M0 — Repository and donor groundwork

- [x] Pin the shared android32 runtime submodule.
- [x] Inspect the Android Gamepad donor and required imports.
- [x] Add donor audit and import-generation tooling.
- [x] Keep commercial game files outside the repository.

## M1 — Switch startup and packaging

- [x] Build the 32-bit payload in CI.
- [x] Load the ARM32 module and complete JNI/EA startup on hardware.
- [x] Create the EGL surface and enter the frame loop.
- [x] Reach gameplay on a physical Switch.
- [ ] Verify the 64-bit launcher build with a locally supplied original icon.

## M2 — Input

- [x] Map Switch controller input to the Android Gamepad callbacks.
- [x] Correct left-stick Y direction and verify movement on hardware.
- [x] Implement Nintendo face-button placement (A confirm, B cancel).
- [ ] Verify every action and menu transition on hardware.
- [ ] Diagnose and validate native touchscreen input; current implementation did not work in the latest test.

## M3 — Audio and lifecycle

- [ ] Verify audio playback and focus-loss behavior on hardware.
- [ ] Verify suspend/resume and clean exit.
- [ ] Test docked mode and additional controller configurations.

## M4 — Stability and release

- [ ] Verify save/load.
- [ ] Run extended gameplay sessions and record performance/stability.
- [ ] Complete a play-through.
- [ ] Prepare a tagged release with reproducible build instructions and known limitations.
