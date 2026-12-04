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
- [x] Confirm donor ELF load/relocation, constructors and JNI_OnLoad return on physical Switch (hardware debug log).
- [ ] Confirm all runtime imports and native subsystems behave throughout gameplay.

**State:** donor load, relocation, constructors and JNI_OnLoad are confirmed on hardware; sustained native execution remains unverified.

## M3 — EA startup and game data

- [x] Implement EASP, EAThread, EAIO and EAMIO startup calls.
- [x] Extract APK EAMCore.ini and the external published tree.
- [x] Implement game-specific InputStream/AssetManager/AssetFileDescriptor JNI operations.
- [x] Normalize relative and absolute Android external-storage asset paths to the staged published tree.
- [x] Redirect Android `/system/fonts/*` requests to the game's Eurostile fallback font.
- [x] Require the fallback font in the published-archive validation and setup sentinel checks.
- [x] Implement `com/ea/games/Util.getPackage()`, `getContentPath()` and `getTotalMemory()`.
- [x] Register EASP's separate `VirtualKeyboardAndroidDelegate` and its methods.
- [x] Resolve EASP's `resource_Android.cfg` lookups to the file's actual APK asset path.
- [x] Add port-owned Java shim names to the dex-derived `classes.txt` before JNI initialization.
- [x] Normalize absolute Horizon paths returned through AssetManager to APK-relative asset names.
- [x] Add one-shot probes for MainActivity and EASP/style/font asset opens.
- [x] Generate a Switch EASP stylesheet mapping Droid Sans CSS family selectors to the shipped Eurostile TTF's actual family name.
- [x] Serve the generated stylesheet instead of modifying the original APK CSS.
- [x] Log Android `/system/fonts/*` redirects to the Eurostile fallback.
- [x] Distinguish `/system/fonts/` directory enumeration from individual TTF file redirects.
- [x] Trace successful low-level system-font file opens through android32 Bionic wrappers.
- [x] Provide one EAMIO writable root for all three storage getters, chosen by a write-probe.
- [x] Implement AudioCore startup before NativeOnCreate.
- [x] Wire NativeOnCreate and NativeOnSurfaceCreated.
- [x] Confirm EASP, EAThread, EAIO and EAMIO initialization completes on Switch.
- [ ] Confirm EASP opens `resource_Android.cfg` and its `PackedFile` entries.
- [ ] Confirm the Android text-style sheet loads and font faces are registered with `FontServer`.
- [ ] Confirm game resource loading from the published tree, including the system-font fallback.
- [ ] Capture the first visible rendered game frame and reach the main menu.

**State:** EA subsystem startup and surface callbacks are confirmed. The latest hardware run confirmed the generated EASP CSS sidecar is used but still crashed with `FontServer::GetFont() == NULL`. Its log exposed six `/system/fonts/` directory requests incorrectly redirected to a regular TTF. `main` now maps that directory to `assets/published/fonts/` and leaves per-file redirects pointing to Eurostile, with successful file-open tracing. This last change is awaiting build and hardware retest. The five `bad method ID 0x0` warnings are a separate unresolved JNI item.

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
- [x] Confirm EGL context creation and one successful buffer swap on device.
- [ ] Verify visible game rendering, cursor and menu taps.
- [ ] Verify audible sound and audio lifecycle on device.
- [ ] Verify all buttons/sticks and menu/gameplay transitions on device.
- [ ] Verify suspend/resume and handheld/docked behavior.

**State:** EGL context, first buffer swap and entry into the applet frame loop are confirmed; visible rendering, controller behavior and audio playback remain unverified.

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
