# Build and verification status

## Current state

**M0: public source audit, external resources and native binary critical fingerprint verified. M1: generic 32-bit NSP build successful; NRO launcher awaits JPEG icon integration.** The runtime submodule, build scripts, port configuration and minimal adapter/config scaffold are in place.

The user ran `tools/audit_donor.py` locally and supplied its output. The APK contains the expected ARM32 `lib/armeabi/libMassEffect.so`; the external archive contains 1,180 `published/` files. The updated audit tool now checks the reference SHA-256 of the native library, searches the APK itself for `EAMCore.ini`, and verifies two sentinel asset sizes. The game files remain local and are not committed.

| Check | Status | Evidence |
|---|---|---|
| Private GitHub repository and write access | Done | Repository verified |
| Project documentation and source audit | Done | README and docs |
| android32 current upstream revision identified | Done | `4b5e470a494c529ae77cd490c88a91bfe28828f3` |
| Dead Space pinned runtime revision identified | Done | `50b352cfcf5979026789c25c85d058f55acb2b62` |
| android32 port contract inspected | Done | `runtime.mk`, `rt_boot.h`, `dcr_setup.h`, `so_util.h`, `jni.h` |
| Dead Space adapter structure inspected | Done | `ds_main.c`, `ds_loader.c`, `ds_java.c`, `ds_game.c`, `ds_assets.c`, `ds_audio.c` |
| Mass Effect Vita startup/patch model inspected | Done | Selected loader, patch, audio, InputStream and CMake sources |
| Linux Mass Effect startup reference inspected | Done | README, `src/main.cpp`, GPL-3.0 license |
| android32 runtime submodule added | Done | `runtime` gitlink at `50b352c...` |
| Payload/launcher build wrappers added | Done | Root and `launcher/` Makefiles/scripts |
| Target APK/package configuration added | Scaffold | `source/port_config.h`; report confirms the configured library path and ARM32 ELF |
| Adapter entry-point shell added | Scaffold | `source/me_main.c`; intentionally stops before loading game |
| Runtime config loader added | Done | `source/dcr_config.c` |
| Generic 32-bit NSP compile/link | <b>Passed in CI</b> | [Run 47043418711](https://github.com/The1Day/masseffect_nx/actions/runs/47043418711) |
| CI build artifact | Produced | [Artifacts](https://github.com/The1Day/masseffect_nx/actions/runs/47043418711/artifacts) |
| 64-bit NRO launcher build | Pending | User supplied a WebP icon; android32 launcher expects `icon.jpg`; conversion/commit still required |
| Import table | Placeholder only | `source/imports.c` has zero imports; regenerate from exact donor with pinned `gen_imports.py` |
| Local donor ELF audit | Done (report) | ARM32 ELF, 395 undefined symbols, 750 exports; see `docs/SOURCE_AUDIT.md` |
| APK package/version manifest | Pending | `aapt` / `apkanalyzer` were unavailable |
| Native library whole-file SHA-256 | Different from listed hash | Size matches; the reference supports unknown hashes when the 43-region fingerprint matches |
| Native library critical-region SHA-256 | Passed | Actual `14ff0a82e3c073dacb3578f8b1025045e470d9c846cf827db6a7ba110899f8e5` matches reference exactly |
| `EAMCore.ini` inside APK | Passed | Exact reference size and SHA-256 |
| External assets archive layout | Passed at structural/sentinel level | 1,180 files; both reference sentinel sizes match |
| Original game library load | Not implemented | — |
| Main menu boot | Not run | — |
| Switch hardware test | Not run | — |
| Gameplay | Not run | — |

## Confirmed architectural findings

- Dead Space NX pins android32 at `50b352c...`; this repository's `runtime/` submodule points to the same commit.
- The port contract is `port_config.h`, `port_setup_plan`, `port_load(apk)`, `port_run()`, JNI tables and port-specific callbacks.
- The common runtime handles boot/setup/APK discovery and shared ARM32 loader/JNI/platform services.
- The game program is built as a 32-bit NSP. A separate 64-bit launcher NRO handles the forwarder/installation flow.
- The Mass Effect native ARM reference owns the explicit game frame loop; this game is not an Android NativeActivity port.
- Mass Effect has separate EA startup, asset, AudioCore and gamepad-input requirements. These remain to be implemented and verified on Switch.

## Evidence log

### 2026-12-03 — generic NSP cross-build

- **Commit:** `bf2ee3d126f38837cd40403ec8362b9683a3e49a`
- **Workflow:** [GitHub Actions run 47043418711](https://github.com/The1Day/masseffect_nx/actions/runs/47043418711)
- **Toolchain setup:** `libnx32` and `mesa32` downloaded successfully; android32 runtime submodule checked out.
- **Result:** all adapter/runtime C and assembly translation units compiled; linker produced `masseffect_nx.elf`; the build script reported `built ... masseffect_nx.nsp`.
- **Artifact:** [`masseffect_nx-build`](https://github.com/The1Day/masseffect_nx/actions/runs/47043418711/artifacts), uploaded by the workflow.
- **Scope:** generic stub only. This is not a game-library load, NRO launcher build, emulator test or Switch hardware test.

### 2026-12-03 — public source audit and repository integration

- **android32 current main:** `4b5e470a494c529ae77cd490c88a91bfe28828f3`
- **android32 pinned baseline:** `50b352cfcf5979026789c25c85d058f55acb2b62`
- **Dead Space NX:** `c04d636488bf0046141fbf3763272795d5cd3891`
- **Mass Effect Vita:** `fdd0641b568a12712e82df2102d8235b27a4cfb2`
- **Mass Effect native ARM:** `aab222fb38b44e5285483911b787712aade6e1b3`
- **Result:** source audit committed; android32 submodule and non-functional adapter/build scaffold added.

## Reporting rules

- Distinguish source inspection, local donor validation, compilation, library loading, engine initialization, menu boot, gameplay and packaging.
- Preserve exact failure output when a step fails.
- Do not report a test as passed without a reproducible command or captured evidence.
- Never infer compatibility from a successful compile alone.


### 2026-12-03 — local donor audit report received

- APK SHA-1 differs from the Linux reference APK SHA-1; this is not by itself proof of a different native library.
- Expected `lib/armeabi/libMassEffect.so` is present, size 16,952,541 bytes, ELF32 ARM little-endian.
- Audit lists 395 undefined global/weak symbols and 750 exported symbols, including the Gamepad generic-motion callback and the renderer surface-changed callback.
- External ZIP contains 1,184 files, including 1,180 entries under the package-specific `Android/data/com.ea.games.meinfiltrator_gamepad/published/` tree.
- Updated donor-audit tool adds the upstream reference SHA-256 comparison for the library, searches APK entries for `EAMCore.ini`, and checks the sizes of two required published files.
- **Still not complete:** generated import closure, APK manifest verification, native load/relocation, JNI/EA startup, first frame, input/audio, and Switch hardware testing.


### 2026-12-03 — second donor report and critical-region audit update

- `assets/EAMCore.ini` found inside the APK: 3,119 bytes and exact reference SHA-256.
- External `published/`: 1,180 files, 553,649,300 uncompressed bytes; both reference sentinel files match expected sizes.
- `libMassEffect.so` has expected size but a different whole-file SHA-256 from the single reference build.
- The reference validator includes a 43-region SHA-256 fallback for alternate binaries of the expected size/ELF identity. The audit utility now implements that exact ordered-region digest.
- CI run [47053064291](https://github.com/The1Day/masseffect_nx/actions/runs/47053064291): audit utility validation passed; 32-bit NSP build and artifact upload succeeded. Launcher NRO was skipped because `launcher/icon.jpg` is still absent. Artifact ID `15693419314`.


### 2026-12-03 — donor critical fingerprint confirmed

- The updated local audit reports 43 critical regions.
- Actual combined critical-region SHA-256: `14ff0a82e3c073dacb3578f8b1025045e470d9c846cf827db6a7ba110899f8e5`.
- Reference combined critical-region SHA-256: identical.
- Result: the native library passes the Linux ARM reference's donor validation (expected size + ARM ELF identity + matching critical fingerprint), even though the full-file SHA-256 differs.
- This does not constitute a Switch load test or prove all imports/services are implemented.
- The user supplied the launcher artwork as WebP. The pinned android32 launcher build expects `launcher/icon.jpg`; the icon must be converted without redesign before the NRO build can run.
- CI run [47053064291](https://github.com/The1Day/masseffect_nx/actions/runs/47053064291) completed successfully for the 32-bit NSP; the separate launcher build was skipped while the JPEG icon was absent.
