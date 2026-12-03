# Source audit: android32, Dead Space NX and Mass Effect

Audit date: 2026-12-03. This document records source-level facts from the public repositories and the currently known status of the separately uploaded donor files.

## 1. android32 contract

Audited repository: https://github.com/aks796/android32

- Current public `main`: `4b5e470a494c529ae77cd490c88a91bfe28828f3`.
- Revision pinned by Dead Space NX: `50b352cfcf5979026789c25c85d058f55acb2b62`.
- Relevant files at the pinned revision: `runtime.mk`, `source/main.c`, `source/rt_boot.h`, `source/dcr_setup.h`, `source/so_util.h`, `source/jni.h`, `tools/gen_imports.py`.

### Port interface

The generic runtime's main boot:
- prepares paths, logging and configuration;
- starts the Switch applet lifecycle support;
- searches for APKs using the port's role configuration and validates the package manifest;
- runs the setup plan;
- initializes runtime scheduling and self-tests;
- calls `port_run()`.

The port supplies:
- `source/port_config.h`;
- `const RtSetupPlan port_setup_plan`;
- `int port_load(const char *apk)`;
- `void port_run(void)`;
- JNI method/field definitions, class hierarchy and missing-class policy;
- optional weak runtime callbacks.

The generic JNI core is already present. A game port describes the Android-facing methods and objects it must emulate; it does not need to build a second Java VM/JNI dispatch core.

### Shared native loader

The pinned `so_util.h` exposes this order:

1. `so_load`
2. `so_relocate`
3. `so_resolve`
4. optional writable mapping/patch phase
5. `so_finalize`
6. `so_flush_caches`
7. `so_execute_init_array` when the port has prepared the VM/JNI environment and is ready to run constructors

`gen_imports.py` scans the target module's undefined dynamic symbols and the runtime/port source shims, using `tools/imports.cfg` and `tools/imports_needed.txt`. GL functions are resolved separately by the runtime GL layer. The generator fails on an import that has no implementation/declared handling. Do not hand-author a guessed import list.

### Build output

The pinned `runtime.mk` explicitly builds a 32-bit `<TARGET>.nsp`. The 64-bit launcher NRO is a separate target using `runtime/launcher/launcher.mk`. The launcher embeds the NSP and build metadata. This is not a single NRO build.

### Runtime ownership

The runtime already owns the ARM32 execution environment, common Bionic/NDK shims, generic JNI core, SO loader, APK setup/discovery, common EGL/GLES and Switch audio/HID services. The Mass Effect repository should add only game-specific behavior.

## 2. Dead Space NX integration pattern

Audited repository: https://github.com/hazevauks/deadspace_nx

- HEAD: `c04d636488bf0046141fbf3763272795d5cd3891`.
- Runtime gitlink: `runtime` → `50b352cfcf5979026789c25c85d058f55acb2b62`.
- License: MIT.

Relevant source blobs:
- `source/ds_main.c`: `1dffe0ced334e40b14c9f1056b03c4a52e4c0632`.
- `source/ds_loader.c`: `f763aaca7d3b9d6321a9313ab03151e0c485c8e5`.
- `source/ds_java.c`: `8323f5e867249d62e2e14dc841779f997f844284`.
- `source/ds_game.c`: `26c3de94d37757ff93254b6224aa2426c55bf246`.
- `source/ds_assets.c`: `4f09190433b73a11409b00556c056ac0e7788dc9`.
- `source/ds_audio.c`: `cac86196a235c0a49cb9f0fe6cb52d57c5a797a6`.

What is reusable:
- root Makefile includes `runtime/runtime.mk`;
- the 32-bit program and 64-bit launcher have separate build scripts;
- `port_setup_plan`, `port_load` and `port_run` form the game's boot adapter;
- the game module is loaded through android32 `so_util`;
- JNI class handlers are defined by the port and dispatched by the shared runtime core;
- game input, audio and asset adaptation are separate modules.

What is not reusable as Mass Effect implementation:
- Dead Space package/version/native module/import table;
- its GLES 1.1 and AudioTrack assumptions;
- game-specific native exports, offsets, memory layouts and gameplay logic;
- its setup plan and its particular APK asset preparation policy.

The DS source explicitly describes its GLES1 game build and its own native module. These are not evidence of the Mass Effect renderer requirements.

## 3. Mass Effect Vita reference

Audited repository: https://github.com/v-atamanenko/masseffect-vita

- HEAD: `fdd0641b568a12712e82df2102d8235b27a4cfb2`.
- License: MIT.

Selected source:
- `CMakeLists.txt`: VitaSDK toolchain, Vita executable/VPK, VitaGL, Vita audio/controller/kernel APIs, `lib/so_util`, FalsoJNI, libc bridge and Kubridge.
- `loader/main.c`: game-specific startup sequence and frame loop.
- `loader/patch.c`: patch registry and 1.58-specific offsets.
- `loader/android/EAAudioCore.c`: Vita audio output shim.
- `loader/android/java.io.InputStream.c`: Vita filesystem and FalsoJNI asset stream shim.
- `loader/utils/glutil.c`: VitaGL shader conversion/storage.
- `loader/reimpl/*`: Vita-side low-level compatibility implementations.

Use the Vita port for the Mass Effect-specific startup and compatibility knowledge. Do not transplant its low-level runtime, loader, FalsoJNI, platform APIs or CMake build.

The Vita patch file marks some offsets specifically for version 1.58. Those offsets are not automatically valid for this Switch build: verify every patch against the actual target library before enabling it.

## 4. Linux Mass Effect reference

Audited repository: https://github.com/EapRules/masseffect-native-arm

- HEAD: `aab222fb38b44e5285483911b787712aade6e1b3`.
- License: GPL-3.0.

The README targets Mass Effect Infiltrator v1.0.58 Gamepad, documents package `com.ea.games.meinfiltrator_gamepad`, native path `lib/armeabi/libMassEffect.so`, and external data at `assets/EAMCore.ini` plus `assets/published/`.

The inspected `src/main.cpp` states:
- the game is not an Android NativeActivity;
- the port owns the frame loop;
- it calls the library's JNI exports, including `JNI_OnLoad`, `NativeOnCreate`, `NativeOnSurfaceCreated`, and `NativeOnDrawFrame`;
- the Gamepad build has a distinct `MassEffectActivity_NativeDispatchGenericMotionEvent` callback;
- the observed Linux boot path initializes the EA subsystems, then AudioCore/AudioTrack, then `NativeOnCreate` and `NativeOnSurfaceCreated`.

This source is valuable for behavior and diagnostics but not for transplanting Linux/Bionic/SDL code. It is GPL-3.0. No implementation code from it has been copied into this repository.

The Linux README's harness and device results apply to that Linux ARM port, not to Nintendo Switch.

## 5. Mass Effect startup-order comparison

The two Mass Effect references differ in one important placement:

| Stage | Mass Effect Vita source | Linux ARM source |
|---|---|---|
| JNI_OnLoad | Before EA subsystems | Before EA subsystems |
| EASPHandler init | Before EAIO | Before EAIO |
| EAThread init | Before EAIO | Before EAIO |
| EAIO startup | Before EAMIO | Before EAMIO |
| EAMIO storage startup | Before game create | Before game create |
| AudioCore init | After `NativeOnCreate` in Vita source | Before `NativeOnCreate` in Linux source |
| NativeOnCreate | Before AudioCore in Vita source | After AudioCore in Linux source |
| NativeOnSurfaceCreated | After NativeOnCreate | After NativeOnCreate |
| Frame loop | `NativeOnDrawFrame` + swap | `NativeOnDrawFrame` + swap |

The Linux reference's current source explicitly explains why AudioCore must be initialized before the game starts opening sound resources. The initial Switch implementation should follow this more recent, runtime-tested Linux sequence as a hypothesis, but keep the call isolated and validate it against the actual target build. Do not silently mix the two source sequences.

## 6. Donor audit report (user-run)

The user ran `tools/audit_donor.py` locally against `MASS-EFFECT-APK-1.0.58.apk` and `assets.zip`; the report was supplied on 2026-12-03.

### APK and native library

- APK size: 17,893,292 bytes.
- APK SHA-1: `2a6d59c45c407203d5b53ceb554deb027829eaa8`; it does not match the upstream Linux reference APK SHA-1 `ea58b733d3d267ab639431b50539542faa43f0d0`.
- The expected entry `lib/armeabi/libMassEffect.so` is present.
- Native library size: 16,952,541 bytes.
- Reported library SHA-1: `62402531186a834a56494e4b728748175adbb5d3`.
- ELF: ELF32, little-endian, ARM, DYN; PT_LOAD span 11,787,864 bytes.
- The report enumerates 395 undefined global/weak symbols and 750 exported symbols.
- JNI exports include `JNI_OnLoad`, `MassEffect_runEntryPoint`, `NativeOnCreate`, renderer surface-created/changed/destroyed and draw callbacks, plus the Gamepad `NativeDispatchGenericMotionEvent`.
- The exported `Java_com_ea_MassEffect_MassEffect_runEntryPoint` has value `0x00098e90`, the same as ELF `e_entry`. Its JNI signature and call role must be confirmed before invoking it.
- `NativeOnSurfaceChanged` is present in this donor and must be accounted for in the window lifecycle.
- `DT_NEEDED` includes the expected Android graphics/log libraries and legacy absolute NDK sysroot paths for libc/libm/libstdc++.

The library size matches the reference size in the Linux ARM port's donor manifest. Its full-file SHA-256 does **not** match the single reference value: actual `abb05328987d3f0cb7170e8863a8c83c6f64494d560d89202ab4ded9da48e9eb`, reference `deb5d808c398e327edaebc765ac1abf9feaf3ecf1bc7252de02bb9146c4fb62a`.

The reference donor manifest defines 43 ordered critical file regions and their combined SHA-256 `14ff0a82e3c073dacb3578f8b1025045e470d9c846cf827db6a7ba110899f8e5`. The second user-run audit reports exactly this digest: **critical-region match = true**. Its validator accepts an unknown full-file SHA when size, ELF identity and critical-region digest match. Therefore this donor passes the Linux reference's binary fingerprint validation despite its different whole-file SHA-256.

The APK's Android manifest was not parsed because neither `aapt` nor `apkanalyzer` was available. The filename and the package-specific asset path are not independent proof of version code/version name.

### External assets archive

- Archive size: 268,035,514 bytes.
- 1,184 files; 553,718,782 uncompressed bytes.
- 1,180 entries are under `published/`.
- The visible archive root is `Android/data/com.ea.games.meinfiltrator_gamepad/`, with `published/` below it and Android download marker files alongside it.
- No `EAMCore.ini` was found in this external ZIP, but the second local report found it inside the APK at `assets/EAMCore.ini`, with the exact reference size (3,119 bytes) and SHA-256.
- The external archive contains 1,180 files / 553,649,300 uncompressed bytes under `published/`, exceeding the reference thresholds of 1,000 files / 254,000,000 bytes.
- Both sentinel files match the reference sizes: `published/data/level_index.prefabs.sb` 6,101 bytes and `published/data/weapons.prefabs.sb` 28,029 bytes.

### Implementation implications

- Keep the donor module path and ABI as `lib/armeabi/libMassEffect.so`; the inspected ELF matches android32's 32-bit ARM target.
- The 43-region critical fingerprint matches the Linux reference. The native library passes that donor validator; keep the whole-file SHA difference recorded, but it is not a rejection condition for this reference.
- Regenerate `tools/imports_needed.txt` and `source/imports.c` from this exact library using the pinned android32 `gen_imports.py`; do not hand-copy the 395-symbol list.
- GL imports are handled separately by android32's GL resolver. The donor imports vendor-specific AMD, QCOM and NV extensions; verify what Mesa's `eglGetProcAddress` actually supplies and only add compatibility wrappers for confirmed missing functions.
- Normalize the external archive's package-specific path into the port's canonical `assets/published/` tree.
- Do not create a guessed `EAMCore.ini`; its location, size and SHA-256 are now confirmed inside this APK.
- No library load, game initialization, rendering or Switch hardware test has been performed.


## 7. Immediate implementation decisions

1. Use the android32 runtime integration contract and Dead Space NX structure.
2. Pin the first runtime submodule to the exact `50b352c...` revision used by Dead Space NX.
3. Put Mass Effect-specific JNI, EA startup, asset access, input and AudioCore adaptation in this repository.
4. Generate the import table from the actual uploaded donor library; do not copy Dead Space's imports.
5. Do not select the graphics path or enable Vita binary patches until the actual donor ELF is inspected.
6. Keep all copyrighted game files out of Git.
