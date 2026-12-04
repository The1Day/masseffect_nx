# Build and verification status

Updated: 2026-12-04

## Current state

**Both Switch build targets compile and link in CI.** The adapter contains game-specific bootstrap, JNI/EA startup, external asset access, AudioTrack, GLES2 rendering, Switch input and a native frame loop.

**A first physical-Switch launch is confirmed, but the game has not yet reached a verified menu.** The earlier Data Abort at donor offset `0x5F81E4` in FreeType came from requesting Android's missing `/system/fonts/DroidSans.ttf`; the port redirects Android system-font paths to the shipped Eurostile TTF.

The latest hardware dump still reports a Data Abort at donor offset `0x83110C` in `EA::Text::Typesetter::UpdateFontSelection()`. The preceding call through the typesetter's font interface returns `NULL`, and the next instruction dereferences it. This remains the active game-level crash.

The APK's actual `TextStyles_android.css` declares the `Droid Sans` and `Droid Sans Fallback` families. The APK has no TTF assets, while the supplied published tree contains `EurostileLTStd.ttf`, whose internal family name is `Eurostile LT Std`. Redirecting the Android font paths made that TTF readable but did not change the family names requested by the stylesheet. The current `main` source now creates a Switch stylesheet sidecar that maps the 18 Droid Sans family selectors to `Eurostile LT Std`, serves that sidecar for EASP's original stylesheet request, and logs font-path redirects. This source change has not yet been built by CI or retested on hardware.

The five `bad method ID 0x0` warnings in the latest log remain unresolved. The supplied APK DEX does contain `com/ea/blast/MainActivity`, so the earlier hypothesis that those warnings were caused by that class being absent is withdrawn. The port still appends any port-owned shim classes missing from the DEX-derived `classes.txt`, but the exact JNI class/method associated with the five warnings has not been established.

The hardware log confirms successful opens of `TextStyles_android.css`, `resource_Android.cfg`, `EASP.package` and `EASP1.package`. Absolute Horizon paths passed through AssetManager are now normalized to the extracted APK assets tree.

## Latest successful build baseline

| Item | Value |
|---|---|
| Main commit | `cd5d7b2ebd7f474f61138973797d02e8bd7b4c50` |
| Workflow | [GitHub Actions #122](https://github.com/The1Day/masseffect_nx/actions/runs/47233180660) |
| Conclusion | Success |
| Artifact | [masseffect_nx-build](https://github.com/The1Day/masseffect_nx/actions/runs/47233180660/artifacts) |
| Artifact ID | `15786399440` |
| Artifact size | 6,507,560 bytes |
| Payload | `masseffect_nx.nsp` — 32-bit |
| Launcher | `launcher/masseffect_nx.nro` — 64-bit |

CI #122 completed the donor audit and import checks, libnx32 and Mesa32 setup, 32-bit NSP build, 64-bit launcher NRO build and artifact upload. It predates the current EASP CSS family remapping and system-font redirect diagnostics; the current `main` head still needs a fresh cross-build.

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

1. **EASP font-family mapping:** build the latest `main` source and verify setup creates `assets/EASP/TextStyles_switch.css`; the AssetManager log should show EASP's request for `TextStyles_android.css` resolving to that sidecar.
2. **System-font requests:** verify the log shows `/system/fonts/DroidSans*.ttf` paths redirected to `EurostileLTStd.ttf` and that `FontServer::GetFont()` no longer returns `NULL`.
3. **JNI bad method IDs:** the five `bad method ID 0x0` messages remain unexplained. Determine the exact class/name/signature requested by the JNI caller; do not assume they are from `MainActivity`.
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
