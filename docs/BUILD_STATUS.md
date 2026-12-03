# Build and verification status

Updated: 2026-12-04

## Current state

**Both Switch build targets compile and link in CI.** The adapter now contains game-specific bootstrap, JNI/EA startup, external asset access, AudioTrack, GLES2 rendering, Switch input and a native frame loop.

**A first physical-Switch launch is confirmed, but the game has not yet reached a verified menu.** The earlier Data Abort at donor offset `0x5F81E4` in FreeType was caused by the missing Android system font `/system/fonts/DroidSans.ttf`. `main` redirects system-font requests to the game's `assets/published/fonts/EurostileLTStd.ttf`, and setup validates that font.

The latest Atmosphère dump is a different Data Abort at donor offset `0x83110C` in `EA::Text::Typesetter::UpdateFontSelection()`. The typesetter calls `EA::Text::FontServer::GetFont(...)`, receives `NULL`, then dereferences it on the next instruction. The dump does not indicate a glyph-cache failure; the unresolved question is why the requested font cannot be resolved or loaded.

The previous `debug(7).log` also showed missing static `com/ea/games/Util` methods, an unregistered EASP-specific virtual keyboard delegate, and EASP looking for `resource_Android.cfg` under `WinSet/Package/` while the APK stores it in `EASP/WinSet/`. `main` now implements `Util.getPackage()`, `getContentPath()` and `getTotalMemory()`, registers the EASP keyboard delegate methods, and maps both incorrect config lookup variants to the actual APK asset. The latest code is cross-build verified; this EASP/font-loading fix still requires a hardware retest.

## Latest successful main build

| Item | Value |
|---|---|
| Main commit | `11d46756bb359c0763c59e2181e2de6ed114c115` |
| Workflow | [GitHub Actions #111](https://github.com/The1Day/masseffect_nx/actions/runs/47229610033) |
| Conclusion | Success |
| Artifact | [masseffect_nx-build](https://github.com/The1Day/masseffect_nx/actions/runs/47229610033/artifacts) |
| Artifact ID | `15786640207` |
| Artifact size | 6,505,891 bytes |
| Payload | `masseffect_nx.nsp` — 32-bit |
| Launcher | `masseffect_nx.nro` — 64-bit |

CI #111 completed the donor audit and import checks, libnx32 and Mesa32 setup, 32-bit NSP build, 64-bit launcher NRO build and artifact upload. It contains the EASP `Util` methods, EASP keyboard delegate and resource-config path fix. It is a cross-build, not proof of a successful game menu.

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

1. **EASP resource bootstrap:** verify the corrected `resource_Android.cfg` lookup opens the APK file and its two `PackedFile` entries (`Package/Android/EASP.package` and `EASP1.package`) load successfully.
2. **Font lookup:** determine why `FontServer::GetFont()` returns `NULL` during `Typesetter::UpdateFontSelection()`; confirm the Android text style sheet loads and font faces are registered.
3. **First visible frame:** verify a non-black rendered game frame and main menu.
4. **Published assets:** confirm the game resource manager reads the expected `published/` root.
5. **Input:** verify Nintendo layout, menu cursor/taps, both sticks and held fire/cover actions; the previously missing JNI methods are now registered but not hardware-tested.
6. **Audio:** verify AudioCore, short-array writes, buffering, audible playback and lifecycle release.
7. **Gameplay and saves:** verify first mission, transitions, save/load and pause/resume.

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
