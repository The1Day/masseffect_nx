# Build and verification status

Updated: 2026-12-04

## Current state

**Both Switch build targets compile and link in CI.** The adapter contains game-specific bootstrap, JNI/EA startup, external asset access, AudioTrack, GLES2 rendering, Switch input and a native frame loop.

**A first physical-Switch launch is confirmed, but the game has not yet reached a verified menu.** The earlier Data Abort at donor offset `0x5F81E4` in FreeType came from requesting Android's missing `/system/fonts/DroidSans.ttf`; the port redirects Android system-font paths to the shipped Eurostile TTF.

The latest hardware dump still reports a Data Abort at donor offset `0x83110C` in `EA::Text::Typesetter::UpdateFontSelection()`. The preceding call through the typesetter's font interface returns `NULL`, and the next instruction dereferences it. This remains the active game-level crash.

The APK's `TextStyles_android.css` requests the Droid Sans families, while the published tree supplies `EurostileLTStd.ttf` with internal family name `Eurostile LT Std`. The `debug(10).log` confirms that the 18-selector Switch sidecar is generated, is served in place of the original stylesheet, and that EASP opens the config and both EASP packages. Thus the CSS-sidecar path fix is active on hardware, but the `FontServer::GetFont()` crash remains.

The same log contains six path redirects for `/system/fonts/` with no filename. `port_path_fixup()` previously matched any string containing `/system/fonts/` and redirected it to `EurostileLTStd.ttf`, regardless of whether the caller requested a directory or a file. In android32, `b_opendir()` also calls `dcr_translate_path()`, so a directory enumeration was being redirected to a regular file and `opendir()` would fail with `ENOTDIR`. The current `main` fix distinguishes the directory from individual font files: `/system/fonts/` maps to the actual `assets/published/fonts` directory, while file requests map to Eurostile. A strong `dcr_path_traced()` override also enables `b_open()`/`b_fopen()` to report successful file opens. This latest fix is committed but still needs a cross-build and a new hardware run.

The five `bad method ID 0x0` warnings in the latest log remain unresolved. The supplied APK DEX does contain `com/ea/blast/MainActivity`, so the earlier hypothesis that those warnings were caused by that class being absent is withdrawn. The port still appends any port-owned shim classes missing from the DEX-derived `classes.txt`, but the exact JNI class/method associated with the five warnings has not been established.

The hardware log confirms successful opens of `TextStyles_android.css`, `resource_Android.cfg`, `EASP.package` and `EASP1.package`. Absolute Horizon paths passed through AssetManager are now normalized to the extracted APK assets tree.

## Latest successful build baseline

| Item | Value |
|---|---|
| Main commit | `502a13ddb7fd7096ac78789b1017849d0dd35b52` |
| Workflow | [GitHub Actions #130](https://github.com/The1Day/masseffect_nx/actions/runs/47239525659) |
| Conclusion | Success |
| Artifact | [masseffect_nx-build](https://github.com/The1Day/masseffect_nx/actions/runs/47239525659/artifacts) |
| Artifact ID | `15791012042` |
| Artifact size | 6,509,710 bytes |
| Payload | `masseffect_nx.nsp` — 32-bit |
| Launcher | `launcher/masseffect_nx.nro` — 64-bit |

CI #130 completed the donor audit and import checks, libnx32 and Mesa32 setup, 32-bit NSP build, 64-bit launcher NRO build and artifact upload. It includes the EASP font-family sidecar and system-font redirect diagnostics, but predates the latest directory-versus-file path correction.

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

1. **System-font directory enumeration:** build the latest `main` source and confirm `/system/fonts/` maps to `assets/published/fonts/` as a directory, not to a TTF file. Expect `[me/font] Android font directory ...` in the log.
2. **Actual TTF file opens:** confirm `b_open()`/`b_fopen()` logs a successful open for `/system/fonts/DroidSans.ttf` and that the resolved path is `assets/published/fonts/EurostileLTStd.ttf`.
3. **FontServer:** check whether `FontServer::GetFont()` still returns `NULL` in `Typesetter::UpdateFontSelection()` after directory enumeration works.
4. **JNI bad method IDs:** the five `bad method ID 0x0` messages remain unexplained. Determine the exact class/name/signature requested by the JNI caller; do not assume they are from `MainActivity`.
5. **First visible frame:** verify a non-black rendered game frame and main menu.
6. **Published assets:** confirm the game resource manager reads the expected `published/` root.
7. **Input/audio/gameplay:** test controls, audio, first mission, saves, pause/resume and longer sessions.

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
