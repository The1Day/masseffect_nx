# Build and verification status

Updated: 2026-12-04

## Current state

**The last verified CI baseline builds both Switch targets, and the first physical-Switch launch is confirmed.** The game has not yet reached a verified menu. The latest hardware dump predates the Droid Sans source changes and still reports a Data Abort at donor offset `0x83110C` in `EA::Text::Typesetter::UpdateFontSelection()`: the `FontServer::GetFont()` call returns `NULL`, and the following instruction dereferences that result.

The earlier FreeType crash at donor offset `0x5F81E4` was traced to the missing Android font `/system/fonts/DroidSans.ttf`. The new implementation replaces the Eurostile workaround with the actual Droid Sans family from `jenskutilek/free-fonts`:
- `DroidSans.ttf` — 190,044 bytes; internal family `Droid Sans`, subfamily `Regular`.
- `DroidSans-Bold.ttf` — 191,032 bytes; internal family `Droid Sans`, subfamily `Bold`.
- `DroidSansFallback.ttf` — 3,081,908 bytes; internal family `Droid Sans Fallback`, subfamily `Regular`.

The launcher NRO carries these files in ROMFS. Setup copies them to `assets/system_fonts/`, which is outside `assets/published/` and therefore survives replacement of the user's published archive. Setup validates the exact file sizes and CRCs. The Apache 2.0 license and font attribution are also carried in the NRO and installed under `licenses/DroidSans/`.

`port_path_fixup()` now maps `/system/fonts/` to the real `assets/system_fonts/` directory and preserves the requested filename for individual file opens. The original APK `TextStyles_android.css` is served unchanged: the previous generated `TextStyles_switch.css` sidecar and Droid Sans-to-Eurostile selector rewrite have been removed.

**The Droid Sans implementation is source-level only at this point.** It still needs a CI build, a new console launch, confirmation that the directory and all three font files open successfully, and confirmation that EAText registers a usable face. Do not treat the previous hardware log or CI #130 as validation of this change.

The five `bad method ID 0x0` warnings in the previous log remain unresolved. The APK DEX contains `com/ea/blast/MainActivity`; the exact JNI class/method associated with those warnings has not been identified.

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

CI #130 completed the donor audit and import checks, libnx32 and Mesa32 setup, 32-bit NSP build, 64-bit launcher NRO build and artifact upload. It belongs to the old Eurostile-sidecar implementation and predates the Droid Sans import; it is not a build or test of the current font branch.

## Implemented and build-verified

| Area | Current implementation | Verification boundary |
|---|---|---|
| Shared runtime | android32 submodule at `50b352cfcf5979026789c25c85d058f55acb2b62` | Submodule checkout and cross-build pass |
| Donor load path | `so_load`, relocation, import resolution, finalize, constructors, JNI_OnLoad | Hardware log confirms ELF load/relocation, constructors and JNI_OnLoad returned |
| Imports | 218/218 non-GL imports bound; 177 GL imports delegated to GL layer | CI `gen_imports.py --check` passes |
| JNI / EA startup | JNI core, EASP, EAThread, EAIO, EAMIO; shared writable EAMIO path selected by a real write probe | Hardware log confirms JNI startup and all four EA subsystem calls completed; newly registered sensor/touch/keyboard callbacks await runtime retest |
| External data | APK EAMCore extraction, external published ZIP extraction, relative/absolute Android path normalization | Earlier setup run confirms published tree; game resource loading remains to be retested |
| System fonts | Launcher-ROMFS delivery of Droid Sans Regular/Bold/Fallback; setup install to `assets/system_fonts/`; filename-preserving Android path bridge; size/CRC checks | Source implementation only; current branch still needs CI and physical-Switch verification |
| Asset JNI | InputStream, AssetManager, AssetFileDescriptor operations | Compiles; game resource access not device-tested |
| Audio | AudioTrack JNI, PCM16 ring, 44.1 → 48 kHz resampling, audout pump, AudioCore init | Compiles; no Switch playback test |
| Graphics | EGL window surface and GLES2 context; frame present; GLES2 cursor overlay | Hardware log confirms EGL context and one successful eglSwapBuffers; visible game content is unverified |
| Input | Nintendo face-button layout, inverted left-stick Y, Gamepad generic-motion, controller virtual cursor and native Switch touchscreen pointer events | Source updated; CI build and physical input retest pending |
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

1. **Launcher ROMFS packaging:** build the launcher and confirm the NRO contains the three binary TTFs, the Apache 2.0 license and the attribution notice. The fallback TTF is stored as fixed-size Base64 parts in source and decoded during the launcher build.
2. **Setup installation:** confirm the first-run setup copies all three files into `assets/system_fonts/`, keeps licenses under `licenses/DroidSans/`, and logs the expected sizes and CRCs.
3. **Android directory enumeration:** confirm `/system/fonts/` maps to `assets/system_fonts/` as a directory, not to a regular file. The `[path]` and `[me/font]` log lines should show the translated directory.
4. **Actual font opens:** confirm the Android file requests for `DroidSans.ttf`, `DroidSans-Bold.ttf` and `DroidSansFallback.ttf` resolve to matching files with the expected byte sizes.
5. **FontServer:** check whether `FontServer::GetFont()` still returns `NULL` in `Typesetter::UpdateFontSelection()` after the correct files are opened and enumerated.
6. **JNI bad method IDs:** the five `bad method ID 0x0` messages remain unexplained. Determine the exact class/name/signature requested by the JNI caller; do not assume they are from `MainActivity`.
7. **First visible frame:** verify a non-black rendered game frame and main menu.
8. **Published assets, input/audio/gameplay:** test resource reads, controls, audio, first mission, saves, pause/resume and longer sessions.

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
