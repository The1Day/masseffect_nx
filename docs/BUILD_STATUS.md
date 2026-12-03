# Build and verification status

Updated: 2026-12-03

## Current state

**Both Switch build targets compile and link in CI.** The adapter now contains game-specific bootstrap, JNI/EA startup, external asset access, AudioTrack, GLES2 rendering, Switch input and a native frame loop.

**No run on a physical Nintendo Switch has been verified.** The project has not yet demonstrated a successful donor-library load on the console, a first game frame, audio playback, a working menu or gameplay. A successful build must not be reported as a game boot.

## Latest reproducible build

| Item | Value |
|---|---|
| Main commit | `f053e1497e32ff1ec96f1180a08cf4fead458284` |
| Workflow | [GitHub Actions #76](https://github.com/The1Day/masseffect_nx/actions/runs/47086121852) |
| Conclusion | Success |
| Artifact | [masseffect_nx-build](https://github.com/The1Day/masseffect_nx/actions/runs/47086121852/artifacts) |
| Artifact ID | `15708361756` |
| Artifact size | 6,495,386 bytes |
| Payload | `masseffect_nx.nsp` — 32-bit |
| Launcher | `launcher/masseffect_nx.nro` — 64-bit |

CI #76 completed the donor audit utility check, generated-import coverage check, libnx32 and Mesa32 setup, NSP payload build, launcher NRO build and artifact upload. It includes the guarded orientation handshake and defers Switch HID input until the donor's orientation wait flag has been acknowledged.

Relevant preceding successful builds:
- [#75](https://github.com/The1Day/masseffect_nx/actions/runs/47086017392) — absolute external Android published-path normalization, NSP + NRO.
- [#73](https://github.com/The1Day/masseffect_nx/actions/runs/47085745306) — writable EAMIO storage selection and actual write-probe logic, NSP + NRO.
- [#70](https://github.com/The1Day/masseffect_nx/actions/runs/47085160379) — guarded orientation handshake and AudioCore shutdown, NSP + NRO.
- [#67](https://github.com/The1Day/masseffect_nx/actions/runs/47084348167) — GLES2 depth-buffer config aligned to the donor's 16-bit request, NSP + NRO.

## Implemented and build-verified

| Area | Current implementation | Verification boundary |
|---|---|---|
| Shared runtime | android32 submodule at `50b352cfcf5979026789c25c85d058f55acb2b62` | Submodule checkout and cross-build pass |
| Donor load path | `so_load`, relocation, import resolution, finalize, constructors, JNI_OnLoad | Compiles; not executed on Switch |
| Imports | 218/218 non-GL imports bound; 177 GL imports delegated to GL layer | CI `gen_imports.py --check` passes |
| JNI / EA startup | JNI core, EASP, EAThread, EAIO, EAMIO; shared writable EAMIO path selected by a real write probe | Compiles; native calls not device-tested |
| External data | APK EAMCore extraction, external published ZIP extraction, relative/absolute Android path normalization | Setup code compiles; extraction not device-tested |
| Asset JNI | InputStream, AssetManager, AssetFileDescriptor operations | Compiles; game resource access not device-tested |
| Audio | AudioTrack JNI, PCM16 ring, 44.1 → 48 kHz resampling, audout pump, AudioCore init | Compiles; no Switch playback test |
| Graphics | EGL window surface and GLES2 context; frame present; GLES2 cursor overlay | Compiles; no Switch frame/screenshot test |
| Input | Switch keys, Gamepad generic-motion, d-pad touchscreen cursor, focus reset | Compiles; no physical input test |
| Frame lifecycle | NativeOnCreate, NativeOnSurfaceCreated, NativeOnDrawFrame applet loop, guarded orientation acknowledgement and pre-input gating | Compiles; no game loop test |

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

1. **First physical load:** verify ELF mapping, relocation and JNI_OnLoad on Switch.
2. **EA startup:** confirm all four EA subsystem calls return without JNI exception or native fault.
3. **Asset path:** confirm EAIO and the game's resource manager see the expected `published/` root and load actual files.
4. **First frame:** verify EGL setup, NativeOnCreate, NativeOnSurfaceCreated and a non-black NativeOnDrawFrame.
5. **Input:** verify Nintendo layout, menu cursor/taps, both sticks and held fire/cover actions.
6. **Audio:** verify AudioCore, short-array writes, buffering, audible playback and lifecycle release.
7. **Gameplay:** verify menu, first mission, transitions, saving and pause/resume.
8. **Orientation / storage:** confirm the donor's orientation flag is in the validated writable segment, is acknowledged after present, and the selected EAMIO writable root supports actual save/module-data creation.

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
