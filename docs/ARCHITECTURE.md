# Target architecture

## 1. Goal

Run the Android Gamepad build of Mass Effect: Infiltrator on Nintendo Switch using the shared **android32** Horizon runtime. This repository supplies the game-specific adapter only.

The target package documented by the reference sources is `com.ea.games.meinfiltrator_gamepad`; the native module is expected at `lib/armeabi/libMassEffect.so`. These values still need to be checked against the actual uploaded APK before they are used as hard build constraints.

## 2. Runtime layering

```text
+-------------------------------------------+
| Nintendo Switch / Horizon OS              |
+-------------------------------------------+
                     |
                     v
+-------------------------------------------+
| android32 runtime (runtime/)              |
| - ARM32 execution and Bionic compatibility|
| - shared .so loading / relocation         |
| - generic JNI core                        |
| - EGL/GLES, audio and Switch services     |
| - APK/path/setup/lifecycle infrastructure |
+-------------------------------------------+
                     |
                     v
+-------------------------------------------+
| masseffect_nx game adapter                |
| - port_setup_plan / port_load / port_run  |
| - Mass Effect JNI tables and Java shims   |
| - EA/engine startup sequence              |
| - external game-data access                |
| - AudioCore / AudioTrack adaptation       |
| - controller, touch and cursor mapping    |
| - validated Mass Effect-specific patches  |
+-------------------------------------------+
                     |
                     v
+-------------------------------------------+
| Original Android ARM32 game code + data   |
| libMassEffect.so + assets/EAMCore.ini     |
| assets/published/                          |
+-------------------------------------------+
```

## 3. Confirmed android32 port contract

The pinned runtime exposes a specific integration model (see `runtime/source/rt_boot.h`, `runtime/source/dcr_setup.h`, `runtime/source/so_util.h`, and `runtime/runtime.mk`):

- The port provides `source/port_config.h`; the runtime's `rt_settings.h` includes it.
- The port defines `const RtSetupPlan port_setup_plan` to describe libraries and setup steps.
- The runtime's main boot handles common logging, paths, applet lifecycle, APK discovery/manifest checks, setup/update, scheduler and self-tests.
- The port implements `int port_load(const char *apk)` and `void port_run(void)`.
- The port provides JNI method/field/class hierarchy tables; the generic JNI object model and dispatch core live in android32.
- The loader sequence is `so_load` → `so_relocate` → `so_resolve` → optional writable phase → `so_finalize` → `so_flush_caches`; constructors are explicitly run with `so_execute_init_array`.
- `runtime/tools/gen_imports.py` generates `source/imports.c` from the donor's undefined symbols, available runtime/port shims and `tools/imports.cfg`. It rejects unresolved required imports.

Dead Space NX demonstrates this contract in `source/ds_main.c`, `source/ds_loader.c`, `source/ds_java.c`, `source/ds_game.c`, `source/ds_assets.c`, and `source/ds_audio.c`.

## 4. Responsibility boundaries

| Area | Owner | Mass Effect adapter work |
|---|---|---|
| Horizon entry, process setup, common lifecycle | android32 | Use runtime interfaces/callbacks |
| ARM32 shared-library loading and relocation | android32 `so_util` | Call existing loader and validate target imports |
| Bionic and common NDK shims | android32 | Add only proven missing shims |
| JNI VM core/object model | android32 | Define Mass Effect-specific classes, fields and method handlers |
| APK discovery, manifest, library extraction | android32 setup infrastructure | Define target package/library role and setup plan |
| EGL/GLES backend | android32 | Verify exact target GL imports/profile/extensions |
| Switch audio output | android32 `rt_audout` | Adapt the game's AudioTrack/AudioCore output and sample rate |
| HID controller sampling | android32 `rt_pad` | Translate Switch pad state into game callbacks |
| EA/game initialization | Mass Effect adapter | Preserve and verify the target's actual call sequence |
| Game assets | User-provided data | Mount/serve expected paths; no proprietary data in Git |
| Game compatibility patches | Mass Effect adapter | Port only individually validated, version-matched patches |

## 5. Mass Effect-specific execution model

The Linux ARM reference explicitly documents that this game is **not** driven through `ANativeActivity_onCreate`. The port owns the frame loop and calls the library's JNI exports.

The current reference implementation identifies these lifecycle exports:
- `JNI_OnLoad`
- `Java_com_ea_blast_MainActivity_NativeOnCreate`
- `Java_com_ea_blast_AndroidRenderer_NativeOnSurfaceCreated`
- `Java_com_ea_blast_AndroidRenderer_NativeOnDrawFrame`

The Gamepad build also exposes a gamepad-specific motion callback in the Linux reference:
`Java_com_ea_games_meinfiltrator_1gamepad_MassEffectActivity_NativeDispatchGenericMotionEvent`.

Other key callback families include keyboard, pointer/touch and accelerometer JNI exports. The exact export set and function ABI must be checked against the uploaded APK's `libMassEffect.so`.

## 6. Graphics, audio and input

### Graphics

Do not copy Dead Space's GLES1 assumptions. The Mass Effect reference tree contains conflicting GL clues: its binary dependency notes include `libGLESv1_CM.so`, while the Linux port describes/request an ES2 context and shader path. Resolve this against the actual donor ELF's imports, dynamic dependencies, shader formats and runtime calls before selecting the adapter path.

### Audio

The Mass Effect Linux reference explicitly initializes `AndroidEAAudioCore_Init` with an Android `AudioTrack` compatibility object, stereo PCM16 and a 44.1 kHz engine rate. android32's Switch output is a 48 kHz stereo PCM16 queue. The adapter must bridge this deliberately (including rate conversion/buffering where required); it must not copy the Vita audio-port code.

### Input

The Gamepad build has a dedicated JNI generic-motion callback in addition to key and pointer callbacks. The Vita/Linux ports use virtual touch regions and a software cursor for touch-oriented menus. On Switch, implement the mapping using android32's HID sampling and game-specific JNI callbacks; do not transplant Vita controller APIs.

## 7. Game data

The reference Linux project documents the expected external tree as:

```text
masseffect/
├── assets/
│   ├── EAMCore.ini
│   └── published/
└── lib/
    └── armeabi/
        └── libMassEffect.so
```

The native library may be extracted from the APK by the runtime setup plan. The asset bundle is a separate user-provided input in this project and must be inspected to confirm its exact layout. Keep APKs, `libMassEffect.so`, and `assets/published/` out of Git.

## 8. Design constraints

- One ARM32 runtime, not two.
- The initial runtime baseline should match Dead Space NX's pinned android32 commit; later runtime upgrades are separate, reviewable changes.
- No GPL-3.0 Linux reference implementation code is copied into this repository.
- No VitaSDK, VitaGL, kubridge, sceKernel, sceAudio or sceCtrl backend code is used on Switch.
- No raw game offsets or binary patches are enabled until verified against the target library.
- Distinguish compile, library load, engine init, menu, gameplay and packaging milestones.

## 9. Open questions

- Validate the actual uploaded APK package/version/ABI and ELF headers.
- Inventory all target undefined imports/exports and the exact calling convention.
- Resolve GLES1/GLES2 evidence against the actual library.
- Inspect the supplied assets archive and identify exact root/data paths.
- Confirm the runtime's VM/JNI initialization time relative to the port's constructors.
- Validate audio initialization order and 44.1-to-48 kHz handling on Switch.
- Determine which Vita patches are needed after the Switch boot path is working.
