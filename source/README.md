# Mass Effect adapter source

The android32 port entry points are in `me_main.c`.

## Current implementation

- `port_setup_plan` extracts `libMassEffect.so` from the target APK.
- `port_load(apk)` delegates generic APK setup to android32 and initializes the port-specific timezone compatibility globals.
- `me_compat.c` provides only the ten Mass Effect-specific import shims absent from the pinned runtime.
- `source/imports.c` is generated from the exact donor symbol cache by `runtime/tools/gen_imports.py`; do not edit it by hand.
- `dcr_config.c` supplies the required runtime configuration table.
- `port_run()` still stops with a diagnostic: the native module has not yet been loaded and no game JNI startup has been run.

The 395-symbol donor cache is checked by CI. It includes 177 GL imports handled separately by android32 and 218 non-GL imports; the latter are now covered by runtime shims, port shims or the explicitly declared ABI-safe passthroughs.

## Remaining implementation

- Load, relocate, resolve and finalize `libMassEffect.so` with android32 `so_util`.
- Build the Mass Effect-specific JNI class/method/field registrations using android32's generic JNI core.
- Implement EA/engine startup and renderer surface lifecycle callbacks.
- Normalize and expose the external `published/` data and APK `assets/EAMCore.ini` paths.
- Adapt AudioCore/AudioTrack to android32's audio queue and format.
- Map Switch controls to the Gamepad generic-motion and virtual pointer callbacks.
- Validate GL extension requirements and any narrow, version-checked compatibility workarounds.

Do not add a duplicate ARM32 loader, Bionic layer, general JNI runtime, or EGL/GLES backend here unless a source audit proves android32 lacks a required capability.
