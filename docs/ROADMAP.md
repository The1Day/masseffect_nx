# Implementation roadmap

Milestones track evidence, not code presence alone. A compiled adapter is not proof that the original game boots.

## M0 — Source and donor audit

- [x] Inspect the android32 runtime contract and pin the submodule.
- [x] Inspect Dead Space NX structure and Mass Effect Vita startup behavior.
- [x] Inspect Linux native-ARM startup, AssetManager, AudioTrack and Gamepad behavior (behavioral reference only; no GPL implementation code copied).
- [x] Audit the user-provided ARM32 donor ELF, imports and exports.
- [x] Verify the 43-region native critical fingerprint against the reference.
- [x] Verify the APK-contained EAMCore.ini size/hash.
- [x] Verify package-specific external published tree count/size and sentinel files.
- [ ] Obtain a separate on-device record of manifest package/version and library identity.
  
**State:** source/donor structural audit complete. The whole native-library SHA differs from the reference; critical-region fingerprint matches. The local report did not parse the manifest.

## M1 — Shared runtime and packaging

- [x] Pin android32 submodule at `50b352cfcf5979026789c25c85d058f55acb2b62`.
- [x] Add port configuration, setup plan, build scripts and CI.
- [x] Build the separate 32-bit NSP payload.
- [x] Build the separate 64-bit launcher NRO.
- [x] Validate donor audit tooling and generated import coverage in CI.
- [x] Confirm all 218 non-GL imports are bound and 177 GL imports are delegated to the runtime GL layer.
- [ ] Test installation/forwarder flow on physical Switch.

**State:** both build targets compile/link and are uploaded by CI. Installation and launch on Switch remain unverified.

## M2 — Donor loader and imports

- [x] Implement the `so_util` load/relocate/resolve/finalize sequence.
- [x] Use android32 JNI core and donor JNI_OnLoad.
- [x] Generate the donor import table with the pinned runtime generator.
- [ ] Execute load, relocation and JNI_OnLoad on physical Switch.
- [ ] Confirm constructors and imports behave at runtime.

**State:** implementation compiles; device execution is unverified.

## M3 — EA startup and game data

- [x] Implement EASP, EAThread, EAIO and EAMIO startup calls.
- [x] Extract APK EAMCore.ini and the external published tree.
- [x] Implement game-specific InputStream/AssetManager/AssetFileDescriptor JNI operations.
- [x] Normalize relative and absolute Android external-storage asset paths to the staged published tree.
- [x] Provide one EAMIO writable root for all three storage getters, chosen by a write-probe.
- [x] Implement AudioCore startup before NativeOnCreate.
- [x] Wire NativeOnCreate and NativeOnSurfaceCreated.
- [ ] Confirm EA startup and resource loading on Switch.
- [ ] Capture the first successful game frame.

**State:** source implementation is present and build-verified; actual engine startup and first frame are not confirmed.

## M4 — Graphics, audio and controls

- [x] Create GLES2 EGL context on android32's Switch window.
- [x] Add frame presentation through the runtime GL layer.
- [x] Add a GLES2 software cursor overlay for touch-oriented menus.
- [x] Add AudioTrack JNI methods and bounded 44.1 → 48 kHz PCM audio path.
- [x] Map Nintendo controller buttons to the donor's expected Android keycodes.
- [x] Map Switch sticks to the donor-specific generic-motion export.
- [x] Add d-pad menu navigation and touchscreen pointer down/up.
- [x] Add focus lost/gained input reset and audio pause.
- [x] Add the guarded donor orientation-completion handshake after present.
- [x] Gate HID callbacks until the orientation wait flag is acknowledged.
- [x] Release AudioCore and stop/close audout on frame-loop exit.
- [ ] Verify visible cursor, menu taps and GLES2 rendering on device.
- [ ] Verify audible sound and audio lifecycle on device.
- [ ] Verify all buttons/sticks and menu/gameplay transitions on device.
- [ ] Verify suspend/resume and handheld/docked behavior.

**State:** adapters compile/link. Orientation handshake, writable storage selection and clean audio shutdown are implemented; no physical controller, rendering or audio test has been completed.

## M5 — First playable slice

- [ ] Reach main menu.
- [ ] Navigate menus and start the first mission.
- [ ] Verify movement, aiming, firing, cover, cloak and biotic actions.
- [ ] Verify a save and load.
- [ ] Test transitions, cinematics and suspend/resume.
- [ ] Record performance, memory and stability over a sustained session.

**State:** not started; requires successful physical boot and first-frame verification.

## M6 — Release readiness

- [x] CI produces NSP and launcher NRO artifacts.
- [ ] Verify end-to-end install and launch from a clean SD card.
- [ ] Document known hardware/runtime limitations from actual tests.
- [ ] Reproduce a known-good hardware-tested commit.
- [ ] Verify releases contain no proprietary APK/library/assets.

**State:** packaging build exists; no hardware-tested release yet.
