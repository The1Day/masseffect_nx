# Mass Effect adapter source

The android32 port entry points currently live in `me_main.c`.

Current scaffold:
- `port_setup_plan` extracts `libMassEffect.so` from the target APK;
- `port_load(apk)` delegates generic APK/setup work to android32;
- `port_run()` deliberately stops with a diagnostic because game loading is not implemented;
- `dcr_config.c` supplies the required runtime configuration table;
- `port_config.h` identifies the documented Gamepad package and ARM library path;
- `imports.c` is an empty placeholder and must be replaced by the generated import table from the exact donor.

The generic 32-bit NSP shell has compiled and linked in GitHub Actions. That confirms the runtime and adapter scaffolding compile together; it does not load the original Mass Effect library.

Planned responsibilities:
- Mass Effect-specific JNI class/method/field tables using the runtime's generic JNI core;
- EA/engine initialization sequence;
- game-data path and AssetManager/InputStream bridge;
- AudioCore/AudioTrack adaptation to android32's audio queue;
- Switch gamepad, pointer/touch and cursor mapping;
- narrowly scoped, version-validated compatibility patches.

Do not add a duplicate ARM32 loader, Bionic layer, general JNI runtime, or EGL/GLES backend here unless the source audit proves that android32 lacks a required capability.
