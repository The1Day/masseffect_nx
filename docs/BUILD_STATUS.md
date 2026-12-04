# Build and verification status

Updated: 2026-12-04

## Current state

**Both Switch build targets compile and link in CI.** The adapter now contains game-specific bootstrap, JNI/EA startup, external asset access, AudioTrack, GLES2 rendering, Switch input and a native frame loop.

**A first physical-Switch launch is confirmed, but the game has not yet reached a verified menu.** The earlier Data Abort at donor offset `0x5F81E4` in FreeType was caused by the missing Android system font `/system/fonts/DroidSans.ttf`. `main` redirects system-font requests to the game's `assets/published/fonts/EurostileLTStd.ttf`, and setup validates that font.

The latest `debug(8).log` repeats the Data Abort at donor offset `0x83110C` in `EA::Text::Typesetter::UpdateFontSelection()`. Disassembly shows a virtual call to `EA::Text::FontServer::GetFont(...)` followed by a dereference of the returned pointer; the pointer is `NULL`. This is still the active game-level crash.

A separate callsite was symbolicated: the five `bad method ID 0x0` messages originate from `EA::Blast::SystemAndroid::GetMainActivityInstance()`, which performs `FindClass("com/ea/blast/MainActivity")` and looks up static `GetInstance()`. The callback existed in `me_jni.c`, but `FindClass` uses the runtime-generated `classes.txt` as a strict allow-list. The synthetic port-owned class was not present, so lookup failed before dispatch. `main` now appends missing shim class names during the `RT_STEP_WITH_ZIP` setup step, after the runtime creates `classes.txt` and before `jni_init()` reads it.

The new adapter also strips `sdmc:` and the game-root prefix from absolute Horizon paths returned to AssetManager, then resolves them under the extracted APK `assets/` tree. One-shot logging has been added for `MainActivity.GetInstance()`, `getAssets()`, and key EASP/style/font asset opens. These fixes compile in CI but have not yet been verified on hardware. The next run must confirm the shim methods are actually called and the EASP package/config/style/font resources open successfully.

## Latest successful main build

| Item | Value |
|---|---|
| Main commit | `3f53094bc202a98b099888fdca8a8b891ab2fad9` |
| Workflow | [GitHub Actions #119](https://github.com/The1Day/masseffect_nx/actions/runs/47232604064) |
| Conclusion | Success |
| Artifact | [masseffect_nx-build](https://github.com/The1Day/masseffect_nx/actions/runs/47232604064/artifacts) |
| Artifact ID | `15786904584` |
| Artifact size | 6,507,561 bytes |
| Payload | `masseffect_nx.nsp` — 32-bit |
| Launcher | `masseffect_nx.nro` — 64-bit |

CI #119 completed the donor audit and import checks, libnx32 and Mesa32 setup, 32-bit NSP build, 64-bit launcher NRO build and artifact upload. This build includes the synthetic shim class registration, absolute AssetManager path normalization and MainActivity callback probes. It is a cross-build, not proof of a successful game menu.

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

1. **JNI shim activation:** verify `classes.txt` contains the synthetic `com/ea/blast/MainActivity` entry and the next log shows `MainActivity.GetInstance()` and `MainActivity.getAssets()` entering the port handlers instead of `bad method ID 0x0`.
2. **EASP resource bootstrap:** verify the log shows successful opens for `resource_Android.cfg`, `Package/Android/EASP.package` and `EASP1.package`.
3. **Font lookup:** verify `TextStyles_android.css` and the requested font files open; determine why `FontServer::GetFont()` returns `NULL` during `Typesetter::UpdateFontSelection()` if the crash remains.
4. **First visible frame:** verify a non-black rendered game frame and main menu.
5. **Published assets:** confirm the game resource manager reads the expected `published/` root.
6. **Input/audio/gameplay:** test controls, audio, first mission, saves, pause/resume and longer sessions.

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
