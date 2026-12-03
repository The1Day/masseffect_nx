# Build and verification status

Updated: 2026-12-04

## Current state

**Both Switch build targets compile and link in CI.** The adapter now contains game-specific bootstrap, JNI/EA startup, external asset access, AudioTrack, GLES2 rendering, Switch input and a native frame loop.

**A first physical-Switch launch is confirmed, but the game has not yet reached a verified menu.** The follow-up Atmosphère report records a Data Abort at donor offset `0x5F81E4` inside FreeType's `FT_Request_Size`. Stack reconstruction identifies the caller as `im::FreeTypeFont::C1(const char*, float)` after `FT_Set_Char_Size`, reached from `im::IFont::CreateDefaultFont()`. That factory hard-codes `/system/fonts/DroidSans.ttf`, which does not exist on Switch. The constructor does not check the `FT_New_Face` result before sizing the face, matching the crash location.

`main` now follows the native-ARM reference's workaround: every `/system/fonts/*` request is redirected to the game-supplied `assets/published/fonts/EurostileLTStd.ttf`. Setup verifies the fallback font is present with the expected size. JNI handlers for the unhandled accelerometer, touch-surface and physical-keyboard methods from the preceding log are also registered. These fixes are committed but have not yet been retested on physical hardware.

## Latest successful main baseline build

| Item | Value |
|---|---|
| Main commit | `8c3cc71b449eb2a9d4b70f59cd66b98f26711d6d` |
| Workflow | [GitHub Actions #97](https://github.com/The1Day/masseffect_nx/actions/runs/47220554718) |
| Conclusion | Success |
| Artifact | [masseffect_nx-build](https://github.com/The1Day/masseffect_nx/actions/runs/47220554718/artifacts) |
| Artifact ID | `15782310717` |
| Artifact size | 6,503,413 bytes |
| Payload | `masseffect_nx.nsp` — 32-bit |
| Launcher | `launcher/masseffect_nx.nro` — 64-bit |

CI #97 completed the donor audit utility check, generated-import coverage check, libnx32 and Mesa32 setup, NSP payload build, launcher NRO build and artifact upload on `main`. It predates the FreeType system-font redirect and JNI delegate additions; the build for those fixes is tracked separately.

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
| JNI / EA startup | JNI core, EASP, EAThread, EAIO, EAMIO; shared writable EAMIO path selected by a real write probe | Hardware log confirms JNI startup and all four EA subsystem calls completed; newly registered sensor/touch/keyboard callbacks await runtime retest |
| External data | APK EAMCore extraction, external published ZIP extraction, relative/absolute Android path normalization, Eurostile fallback font sentinel | Earlier setup run confirms published tree; fallback-font check awaits new build/hardware retest |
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

1. **System-font workaround:** verify on Switch that the fallback font opens and the application gets past the EA splash. The code now maps `/system/fonts/*` to the shipped Eurostile font; the latest crash was traced to the absent Android `DroidSans.ttf`.
2. **First visible frame:** verify a non-black rendered game frame and main menu.
3. **Asset path:** confirm EAIO and the game's resource manager read the expected `published/` root and load actual files.
4. **Input:** verify Nintendo layout, menu cursor/taps, both sticks and held fire/cover actions; the missing JNI methods from the previous trace are now registered but not hardware-tested.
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
