# Build and verification status

Updated: 2026-12-04

## Current state

**Both Switch build targets compile and link in CI.** The adapter now contains game-specific bootstrap, JNI/EA startup, external asset access, AudioTrack, GLES2 rendering, Switch input and a native frame loop.

**A first physical-Switch launch is now confirmed, but a successful game boot to menu or playable state is not.** The supplied debug log records successful donor load/relocation, JNI_OnLoad, EASP/EAThread/EAIO/EAMIO initialization, NativeOnCreate, surface callbacks, EGL context creation, one successful eglSwapBuffers and entry into the frame loop. The log ends after the EAMTPlatform device-profile output; it contains no explicit exception or native backtrace, so the exact stop/crash point remains unknown. Do not claim a visible game frame, menu or gameplay from this trace alone.

## Latest reproducible build

| Item | Value |
|---|---|
| Main commit | `0a05979a78e1d52fcc5006bda545001140f63b1c` |
| Workflow | [GitHub Actions #92](https://github.com/The1Day/masseffect_nx/actions/runs/47218807663) |
| Conclusion | Success |
| Artifact | [masseffect_nx-build](https://github.com/The1Day/masseffect_nx/actions/runs/47218807663/artifacts) |
| Artifact ID | `15781195508` |
| Artifact size | 6,504,007 bytes |
| Payload | `masseffect_nx.nsp` — 32-bit |
| Launcher | `launcher/masseffect_nx.nro` — 64-bit |

CI #92 completed the donor audit utility check, generated-import coverage check, libnx32 and Mesa32 setup, NSP payload build, launcher NRO build and artifact upload. The run was green on the platform-profile branch before the repository cleanup/documentation-only commits.

Relevant preceding successful builds:
- [#75](https://github.com/The1Day/masseffect_nx/actions/runs/47086017392) — absolute external Android published-path normalization, NSP + NRO.
- [#73](https://github.com/The1Day/masseffect_nx/actions/runs/47085745306) — writable EAMIO storage selection and actual write-probe logic, NSP + NRO.
- [#70](https://github.com/The1Day/masseffect_nx/actions/runs/47085160379) — guarded orientation handshake and AudioCore shutdown, NSP + NRO.
- [#67](https://github.com/The1Day/masseffect_nx/actions/runs/47084348167) — GLES2 depth-buffer config aligned to the donor's 16-bit request, NSP + NRO.

## Implemented and build-verified

| Area | Current implementation | Verification boundary |
|---|---|---|
| Shared runtime | android32 submodule at `50b352cfcf5979026789c25c85d058f55acb2b62` | Submodule checkout and cross-build pass |
| Donor load path | `so_load`, relocation, import resolution, finalize, constructors, JNI_OnLoad | Hardware log confirms ELF load/relocation, constructors and JNI_OnLoad returned |
| Imports | 218/218 non-GL imports bound; 177 GL imports delegated to GL layer | CI `gen_imports.py --check` passes |
| JNI / EA startup | JNI core, EASP, EAThread, EAIO, EAMIO; shared writable EAMIO path selected by a real write probe | Hardware log confirms JNI startup and all four EA subsystem calls completed |
| External data | APK EAMCore extraction, external published ZIP extraction, relative/absolute Android path normalization | Setup code compiles; extraction not device-tested |
| Asset JNI | InputStream, AssetManager, AssetFileDescriptor operations | Compiles; game resource access not device-tested |
| Audio | AudioTrack JNI, PCM16 ring, 44.1 → 48 kHz resampling, audout pump, AudioCore init | Compiles; no Switch playback test |
| Graphics | EGL window surface and GLES2 context; frame present; GLES2 cursor overlay | Hardware log confirms EGL context and one successful eglSwapBuffers; visible game content is unverified |
| Input | Switch keys, Gamepad generic-motion, d-pad touchscreen cursor, focus reset | Compiles; no physical input test |
| Frame lifecycle | NativeOnCreate, NativeOnSurfaceCreated, NativeOnSurfaceChanged and applet frame-loop entry | Hardware log confirms lifecycle callbacks and frame-loop entry; rendered game frame/menu remain unverified |

## Donor and asset audit evidence

The user supplied a local audit report; the following values are from that report:

- APK: 17,893,292 bytes; the local audit did not parse its Android manifest.
- Native library: `lib/armeabi/libMassEffect.so`, 16,952,541 bytes, ELF32 ARM little-endian.
- Native exports: 750; undefined symbols: 395.
- ELF entry: `0x00098e90`; PT_LOAD span: 11,787,864 bytes.
- Reference whole-file SHA-256 differs from this donor.
- The combined digest of 43 critical regions matches the reference exactly: `14ff0a82e3c073dacb3578f8b1025045e470d9c846cf827db6a7ba110899f8e5`.
- `assets/EAMCore.ini`: 3,119 bytes and exact reference SHA-256.
- External archive: 1,184 entries; 1,180 under the package-specific `published/` tree; 553,649,300 uncompressed published bytes.
- Both supplied sentinel resources match the expected sizes.

The local report does not prove a full manifest/version match, successful import resolution on device, or runtime compatibility. The APK's manifest is checked by android32 during boot; package/version confirmation from the exact user APK is still an explicit runtime checkpoint.

## Known runtime blockers / unverified work

1. **Post-platform initialization stop:** the supplied log ends after the EAMTPlatform device profile. It logs unhandled JNI methods for `AccelerometerAndroidDelegate`, `PhysicalKeyboardAndroidDelegate.IsNavigationVisible()` and `TouchSurfaceAndroid.IsTouchScreenMultiTouch()`; their role in the stop is not yet established, and the log has no exception/backtrace.
2. **First visible frame:** verify a non-black rendered game frame and main menu.
3. **Asset path:** confirm EAIO and the game's resource manager read the expected `published/` root and load actual files.
4. **Input:** verify Nintendo layout, menu cursor/taps, both sticks and held fire/cover actions.
5. **Audio:** verify AudioCore, short-array writes, buffering, audible playback and lifecycle release.
6. **Gameplay and saves:** verify first mission, transitions, save/load and pause/resume.
7. **Orientation / storage:** confirm the donor's orientation flag is acknowledged after present and the selected EAMIO writable root supports actual save/module-data creation.

## Runtime test procedure

Place the user's own APK and `assets.zip` in `/switch/masseffect_nx/`. The ZIP must contain `Android/data/com.ea.games.meinfiltrator_gamepad/published/`. Install the NSP/NRO from the latest artifact and run it on Switch.

For the first test, retain:
- `/switch/masseffect_nx/debug.log`
- the last on-screen message or crash screen
- whether the game reaches the first menu/frame

These are the next evidence needed to progress beyond compile/link verification.

## Reporting rules

- Distinguish donor/source analysis, compile/link, device load, JNI startup, first frame, menu, gameplay and long-run stability.
- Never claim hardware success from a successful CI build.
- Preserve the exact failing log and commit for each runtime issue.
- Do not commit commercial APKs, `libMassEffect.so` or user assets.
