# Build and verification status

## Current state

**Milestone: M0 source audit partially complete; M1 integration scaffold added.** The public reference source trees and android32 integration contract have been inspected. The runtime submodule and basic build/adapter scaffold are now present. No compile or Switch build has been run.

The uploaded APK and assets archive are present in the conversation file store, but their bytes have not yet been successfully inspected in the local build environment.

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
| Target APK/package configuration added | Scaffold | `source/port_config.h`; donor still needs verification |
| Adapter entry-point shell added | Scaffold | `source/me_main.c`; intentionally stops before loading game |
| Import table | Placeholder only | `source/imports.c` has zero imports; do not load game |
| Actual uploaded APK metadata/ELF revalidated | Pending | Local binary inspection not completed |
| Actual assets archive layout verified | Pending | Local archive inspection not completed |
| Adapter/generic NSP compile | Not run | — |
| 64-bit NRO launcher build | Not run | — |
| Original game library load | Not implemented | — |
| Main menu boot | Not run | — |
| Gameplay | Not run | — |

## Confirmed architectural findings

- Dead Space NX pins android32 at `50b352c...`; this repository's `runtime/` submodule points to the same commit.
- The port contract is `port_config.h`, `port_setup_plan`, `port_load(apk)`, `port_run()`, JNI tables and port-specific callbacks.
- The common runtime handles boot/setup/APK discovery and shared ARM32 loader/JNI/platform services.
- The game program is built as a 32-bit NSP. A separate 64-bit launcher NRO handles the forwarder/installation flow.
- The Mass Effect native ARM reference owns the explicit game frame loop; this game is not an Android NativeActivity port.
- Mass Effect has separate EA startup, asset, AudioCore and gamepad-input requirements. These remain to be implemented and verified on Switch.

## Evidence log

### 2026-12-03 — public source audit and repository integration

- **android32 current main:** `4b5e470a494c529ae77cd490c88a91bfe28828f3`
- **android32 pinned baseline:** `50b352cfcf5979026789c25c85d058f55acb2b62`
- **Dead Space NX:** `c04d636488bf0046141fbf3763272795d5cd3891`
- **Mass Effect Vita:** `fdd0641b568a12712e82df2102d8235b27a4cfb2`
- **Mass Effect native ARM:** `aab222fb38b44e5285483911b787712aade6e1b3`
- **Result:** source audit committed; android32 submodule and non-functional adapter/build scaffold added. No compiler or Switch runtime was executed.

## Reporting rules

- Distinguish source inspection, local donor validation, compilation, library loading, engine initialization, menu boot, gameplay and packaging.
- Preserve exact failure output when a step fails.
- Do not report a test as passed without a reproducible command or captured evidence.
- Never infer compatibility from an upstream port's successful build or test on another device.
