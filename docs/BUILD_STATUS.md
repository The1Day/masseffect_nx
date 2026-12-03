# Build and verification status

## Current state

**Milestone: M0 source audit (partially complete).** The public reference source trees and the android32 integration contract have been inspected. The uploaded APK and assets archive are present in the conversation file store, but their bytes have not yet been successfully inspected in the local build environment.

| Check | Status | Evidence |
|---|---|---|
| Private GitHub repository and write access | Done | Repository verified |
| Initial project documentation | Done | README and docs |
| android32 current upstream revision identified | Done | `4b5e470a494c529ae77cd490c88a91bfe28828f3` |
| Dead Space pinned runtime revision identified | Done | `50b352cfcf5979026789c25c85d058f55acb2b62` |
| android32 port contract inspected | Done | `runtime.mk`, `rt_boot.h`, `dcr_setup.h`, `so_util.h`, `jni.h` at pinned revision |
| Dead Space adapter structure inspected | Done | `ds_main.c`, `ds_loader.c`, `ds_java.c`, `ds_game.c`, `ds_assets.c`, `ds_audio.c` |
| Mass Effect Vita startup/patch model inspected | Done | `loader/main.c`, `loader/patch.c`, `EAAudioCore.c`, `InputStream.c`, `CMakeLists.txt` |
| Linux Mass Effect startup reference inspected | Done | `src/main.cpp`, README, GPL-3.0 license |
| Actual uploaded APK metadata/ELF revalidated | Pending | Local binary inspection not completed |
| Actual assets archive layout verified | Pending | Local archive inspection not completed |
| Runtime submodule added | Pending | — |
| Adapter compile | Not run | — |
| Generic NSP/NRO build | Not run | — |
| Original game library load | Not run | — |
| Main menu boot | Not run | — |
| Gameplay | Not run | — |

## Confirmed architectural findings

- Dead Space NX's `runtime/` gitlink points to android32 commit `50b352c...`.
- The port contract is `port_config.h`, `port_setup_plan`, `port_load(apk)`, `port_run()`, JNI tables and port-specific callbacks.
- The common runtime handles boot/setup/APK discovery and the shared ARM32 loader/JNI/platform services.
- The game program is built as a 32-bit NSP. A separate 64-bit launcher NRO handles the forwarder/installation flow.
- The Mass Effect native ARM reference owns the explicit game frame loop; this game is not an Android NativeActivity port.
- Mass Effect has separate EA startup, asset, AudioCore and gamepad-input requirements. These remain to be implemented and verified on Switch.

## Evidence log

### 2026-12-03 — public source audit

- **android32 current main:** `4b5e470a494c529ae77cd490c88a91bfe28828f3`
- **android32 revision pinned by Dead Space NX:** `50b352cfcf5979026789c25c85d058f55acb2b62`
- **Dead Space NX:** `c04d636488bf0046141fbf3763272795d5cd3891`
- **Mass Effect Vita:** `fdd0641b568a12712e82df2102d8235b27a4cfb2`
- **Mass Effect native ARM:** `aab222fb38b44e5285483911b787712aade6e1b3`
- **Result:** integration contract and game boot requirements documented. No compiler or Switch runtime was executed.

## Reporting rules

- Distinguish source inspection, local donor validation, compilation, library loading, engine initialization, menu boot, gameplay and packaging.
- Preserve exact failure output when a step fails.
- Do not report a test as passed without a reproducible command or captured evidence.
- Never infer compatibility from an upstream port's successful build or test on another device.
