# Reference projects and audited revisions

This file records which source revisions were inspected and what each project is allowed to inform. Revisions below were read from GitHub on 2026-12-03.

## Revisions

| Project | Repository | Inspected revision | License / role |
|---|---|---|---|
| android32 | https://github.com/aks796/android32 | current `main`: `4b5e470a494c529ae77cd490c88a91bfe28828f3` | Shared runtime; README and LICENSE identify MIT |
| android32 baseline used by Dead Space | https://github.com/aks796/android32 | `50b352cfcf5979026789c25c85d058f55acb2b62` | Exact gitlink pinned by Dead Space NX; initial integration baseline |
| Dead Space NX | https://github.com/hazevauks/deadspace_nx | `c04d636488bf0046141fbf3763272795d5cd3891` | MIT; primary structural reference |
| Mass Effect Vita | https://github.com/v-atamanenko/masseffect-vita | `fdd0641b568a12712e82df2102d8235b27a4cfb2` | MIT; Mass Effect-specific init/patch reference |
| Mass Effect native ARM | https://github.com/EapRules/masseffect-native-arm | `aab222fb38b44e5285483911b787712aade6e1b3` | GPL-3.0; behavior/diagnostic reference only |
| Mass Effect Infiltrator Revived | https://github.com/RedMemories/MassEffectInfiltratorRevived | Not audited in this pass | Supplementary research only |

## Why pin android32 at `50b352c...` first?

The current Dead Space NX tree contains a gitlink at `runtime` pointing to exactly `50b352cfcf5979026789c25c85d058f55acb2b62`. Its port source and build system are written against that runtime baseline. The public android32 `main` branch has since moved to `4b5e470...`.

For an initial port, use the same pinned runtime revision as the structural reference. After Mass Effect's adapter compiles and boots on that baseline, evaluate an upgrade to newer android32 in a separate change.

## Intended use

### android32

The Switch runtime and build foundation: ARM32 environment, common Bionic and NDK shims, JNI core, SO loader, EGL/GLES, path/setup services, audio output, controller sampling and 64-bit launcher infrastructure.

### Dead Space NX

The reference for how a game adapter is arranged around android32:
- `.gitmodules` maps `runtime/` to android32.
- the root `Makefile` sets `TARGET` and `PORT_NPDM_PROGRAM_ID`, then includes `runtime/runtime.mk`;
- `build.sh` delegates to `runtime/tools/docker_build.sh`;
- `source/port_config.h` describes the Android package/ABI and setup role;
- `source/ds_main.c` supplies `port_setup_plan`, `port_load()` and `port_run()`;
- the game-specific source uses android32's shared `so_util`, JNI core, GL layer and audio output.

Do not reuse Dead Space's package ID, native module name, imports, JNI symbol tables, GLES1 assumptions, memory layout, offsets or game logic.

### Mass Effect Vita

Use for the Mass Effect v1.0.58 Gamepad startup and game-specific behavior: EA initialization, Java/JNI class needs, resource access, input semantics, and the rationale for compatibility patches.

Do not copy its Vita loader, FalsoJNI runtime, `so_util`, libc bridge, VitaGL, kubridge, VitaSDK kernel/controller/audio calls or Vita thread model.

### Mass Effect native ARM

Use to compare the target's behavior on a newer Linux ARM environment and to understand its current tested startup sequence, assets, controller callbacks and graphics/audio diagnostics.

**License boundary:** this project is GPL-3.0. No code from it is copied into this repository. Any future decision to reuse implementation code requires a separate licensing decision and must be recorded before copying.

## Audit checklist

- [x] Inspect repository heads and Dead Space runtime gitlink.
- [x] Inspect android32 runtime integration headers and build contract.
- [x] Inspect Dead Space adapter, loader, JNI, assets, audio and frame loop.
- [x] Inspect Mass Effect Vita CMake, startup and patch registration.
- [x] Inspect Linux Mass Effect startup and integration notes.
- [ ] Inspect the exact uploaded APK and verify its ELF metadata/hash.
- [ ] Inspect the exact uploaded assets archive and verify content paths.
- [ ] Select and commit the initial android32 submodule revision.
- [ ] Build the generic runtime and launcher.

## Source revision log

| Component | Revision | Audit status |
|---|---|---|
| android32 current main | `4b5e470a494c529ae77cd490c88a91bfe28828f3` | Source inspected |
| android32 Dead Space baseline | `50b352cfcf5979026789c25c85d058f55acb2b62` | Integration headers inspected |
| Dead Space NX | `c04d636488bf0046141fbf3763272795d5cd3891` | Source files inspected |
| Mass Effect Vita | `fdd0641b568a12712e82df2102d8235b27a4cfb2` | Selected source files inspected |
| Mass Effect native ARM | `aab222fb38b44e5285483911b787712aade6e1b3` | README/main startup inspected |
