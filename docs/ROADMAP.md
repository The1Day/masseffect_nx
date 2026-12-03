# Implementation roadmap

Milestones are evidence-based. A compile is not a game boot, and a game boot is not proof of gameplay.

## M0 — Source and donor audit

- [x] Inspect android32 port integration contract and build model.
- [x] Inspect Dead Space NX's exact runtime gitlink and adapter structure.
- [x] Inspect Mass Effect Vita startup and patch registration.
- [x] Inspect Linux Mass Effect startup, assets, audio and input behavior.
- [x] Inspect the uploaded APK's native library path, ARM32 ELF header, load span, imports and exports via the user's local audit report.
- [x] Verify the external archive's package-specific root and published file count/size from the user's local audit report.
- [ ] Confirm the native library against the reference SHA-256 and locate/validate `assets/EAMCore.ini` inside the APK using the updated audit script.
- [ ] Verify the Android manifest package/version and audit all required asset sentinels.
- [x] Add a first-party audit note with exact source hashes and remaining unknowns.

The public-source portion, donor ELF review, critical fingerprint, APK-contained INI and external resource sentinels are complete. The Android manifest package/version check remains open.

## M1 — Integrate and build the generic runtime

- [x] Add android32 as the `runtime/` submodule at the selected baseline commit.
- [x] Add the port Makefile, wrapper build script, launcher Makefile and launcher build script.
- [x] Add the target package/ABI configuration scaffold.
- [x] Add `port_setup_plan`, `port_load()` and `port_run()` stubs.
- [x] Add the required runtime config hook.
- [x] Build and link the generic 32-bit NSP in GitHub Actions.
- [ ] Add/provide a launcher icon and build the separate 64-bit NRO launcher.
- [ ] Record and verify a full local toolchain build.

**Exit criteria:** reproducible generic runtime/launcher build before game-specific code is loaded. The NSP half is now verified; launcher NRO remains.

## M2 — Donor validation and import closure

- [x] Inspect the donor library's ARM32 ELF headers, imports/exports and load span from the local audit report.
- [x] Confirm the external archive contains the expected package-specific `published/` tree at sufficient file count/size.
- [x] Find and validate `EAMCore.ini` inside APK against the reference size/hash.
- [x] Verify `published/` tree thresholds and two sentinel files.
- [x] Compare the native library's 43-region critical fingerprint; it matches the reference exactly.
- [ ] Verify the APK manifest's package and version.
- [ ] Replace the empty `source/imports.c` using android32's `gen_imports.py`.
- [ ] Compare every unresolved symbol against android32 shims and identify only genuinely missing services.
- [ ] Load and relocate the game library through android32 `so_util`.
- [ ] Validate imports before running constructors.
- [ ] Initialize the runtime's JNI core and the minimal Mass Effect class/method tables.

**Exit criteria:** the exact target library maps, relocates and resolves its required imports on Switch.

## M3 — EA/engine startup and game data

- [ ] Implement the verified EA subsystem initialization sequence.
- [ ] Provide the expected asset/resource directory through Mass Effect-specific JNI/IO handlers.
- [ ] Validate constructor and `JNI_OnLoad` execution.
- [ ] Call `NativeOnCreate` and `NativeOnSurfaceCreated` in the verified order.
- [ ] Capture logs through the first successful frame.

**Exit criteria:** stable engine initialization and first frame with the supplied data.

## M4 — Graphics, audio and input

- [ ] Resolve the donor's actual GLES profile, symbols, shader formats and required extensions.
- [ ] Confirm Mesa32 support on Switch for the donor's renderer; add a fallback only for observed unsupported formats.
- [ ] Adapt AudioCore/AudioTrack to android32's audio queue and sample-rate requirements.
- [ ] Map Switch HID to gamepad generic-motion, key and pointer callbacks.
- [ ] Add cursor/virtual touch controls for the touch-oriented UI.
- [ ] Verify suspend/resume and handheld/docked behavior.

**Exit criteria:** stable, interactive menu with rendering, input and sound.

## M5 — Gameplay

- [ ] Main menu and first mission.
- [ ] Movement, aiming, firing, weapon switching and zero-G controls.
- [ ] Mission transitions, cut-scenes and saves.
- [ ] Performance, stability, memory and suspend/resume.
- [ ] Full-campaign test before describing the game as playable.

**Exit criteria:** documented gameplay scope and known limitations.

## M6 — Packaging

- [ ] Reproducible 32-bit NSP and 64-bit launcher NRO.
- [ ] Document user-supplied APK/assets setup and expected paths.
- [ ] Verify no proprietary binaries/data are in the repo or release.
- [ ] Record checksums for built artifacts and a known-good source revision.

**Exit criteria:** reproducible, game-data-free port package.
