# Architecture

Mass Effect: Infiltrator for Nintendo Switch is a game-specific adapter built on the shared [android32](https://github.com/aks796/android32) Horizon runtime.

The port targets the Android Gamepad edition of Mass Effect: Infiltrator. The Android package identifier is `com.ea.games.meinfiltrator_gamepad`; the native ARM32 module is `lib/armeabi/libMassEffect.so`.

## Runtime layers

```text
Nintendo Switch / Horizon OS
        |
        v
android32 runtime
  - ARM32 execution and shared-library loading
  - Bionic compatibility and generic JNI core
  - EGL/GLES, audio, HID and lifecycle services
        |
        v
Mass Effect adapter
  - game-specific JNI handlers and startup
  - APK asset and published-data paths
  - AudioTrack / AudioCore bridge
  - controller, cursor and pointer translation
        |
        v
User-provided Android game files
  - APK and native ARM32 library
  - EAMCore.ini and published game data
```

## Responsibility boundaries

| Area | Owner |
|---|---|
| Horizon process lifecycle, ARM32 runtime and generic JNI | android32 submodule |
| Game-specific JNI methods, startup order and compatibility shims | `source/` |
| Controller and pointer translation | `source/me_input.c`, `source/me_cursor.c` |
| AudioTrack and AudioCore adaptation | `source/me_audio.c` |
| APK asset and published-data staging | `source/me_assets.c` |
| Launcher packaging | `launcher/` |

The adapter should use the runtime's existing platform services rather than duplicating its loader, JNI core, graphics backend or Horizon lifecycle.

## Game data

The repository does not contain the commercial APK, native game library or published game data. The user supplies those files locally. They must remain outside Git and must not be attached to public issues or CI artifacts.

## Development references

- [android32](https://github.com/aks796/android32) — runtime implementation and API contract.
- [Dead Space NX](https://github.com/hazevauks/deadspace_nx) — example of a game-specific adapter using android32.

Mass Effect-specific behavior must be validated against the target Android Gamepad edition. Do not assume that another game's imports, offsets, JNI tables or graphics requirements apply here.
