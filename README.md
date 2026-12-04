# Mass Effect: Infiltrator for Nintendo Switch

Unofficial homebrew port of the Android Gamepad edition of **Mass Effect: Infiltrator** (2012) to Nintendo Switch. The project uses the shared [android32](https://github.com/aks796/android32) runtime and loads the game code and data supplied by the user.

This is an independent compatibility project. It is not affiliated with, endorsed by, or sponsored by Electronic Arts.

## Status

**Experimental — boots into gameplay on tested hardware.**

The port has been launched on a physical Nintendo Switch and gameplay has been reached. The left-stick movement direction has been verified after correcting the Y axis. The current controller mapping follows Nintendo face-button positions: A confirms, B cancels, X and Y provide the remaining game actions.

The latest CI build completed successfully. Native touchscreen forwarding is present in the source but did not work in the latest hardware test and remains unresolved. Not all controls, audio, suspend/resume, save/load, or long-session stability have been fully verified.

## What this project does

The repository contains the Switch-specific adapter and build integration. The shared android32 submodule provides the generic ARM32 runtime, JNI core, loader, graphics and Horizon services.

The adapter is responsible for:
- loading the game's ARM32 native module through android32;
- bridging the game's JNI and EA startup interfaces;
- exposing APK and external game data to the engine;
- adapting AudioTrack output to the Switch audio backend;
- translating Switch controller input to the Android Gamepad callbacks.

## Requirements

- A Nintendo Switch running a homebrew-compatible environment.
- The project's build toolchain and submodules for local builds.
- Your own legally obtained Android Gamepad edition of Mass Effect: Infiltrator and its corresponding external game data.

This repository does **not** include the commercial APK, native game library, campaign data, textures, audio, or other proprietary game files.

## User-provided game data

The port expects the Android Gamepad edition and a separate archive containing the package-specific published data. The expected external directory is:

```text
Android/data/com.ea.games.meinfiltrator_gamepad/published/
```

Keep the APK and external data outside this repository. The local setup process consumes user-provided files; do not upload them to GitHub or attach them to public issues.

## Controls

The current mapping is based on the Android Gamepad edition:

| Switch control | Port mapping |
| --- | --- |
| Left stick | Movement |
| Right stick | Generic motion / camera input |
| A | Confirm / accept |
| B | Cancel / back |
| X, Y | Game actions |
| D-pad | Menu navigation / virtual pointer support |

Exact action coverage and menu behavior still require broader hardware testing. Native touchscreen forwarding is currently known not to work.

## Building

The project uses the [android32](https://github.com/aks796/android32) runtime as a Git submodule.

```sh
git clone --recurse-submodules https://github.com/The1Day/masseffect_nx.git
cd masseffect_nx
./build.sh
```

The GitHub Actions workflow builds the 32-bit payload and 64-bit launcher. Build artifacts are test outputs, not game content; verify the accompanying user-data requirements before running them.

## Project layout

| Path | Purpose |
| --- | --- |
| `source/` | Mass Effect-specific Switch adapter |
| `launcher/` | 64-bit homebrew launcher |
| `runtime/` | Pinned android32 runtime submodule |
| `tools/` | Donor audit and import-generation helpers |
| `docs/` | Architecture, compatibility notes and engineering status |

## Reporting issues

Before opening an issue, confirm that it is reproducible with the same game edition and the latest build. Include:
- the exact commit or Actions build used;
- Switch model/firmware and homebrew environment;
- a concise description of the observed behavior;
- relevant port logs with personal or device-identifying information removed.

Do not attach APKs, native libraries, game archives, save files, or copyrighted game assets.

## Credits and references

- [android32](https://github.com/aks796/android32) — shared Horizon ARM32 runtime.
- [Dead Space NX](https://github.com/hazevauks/deadspace_nx) — structural reference for an android32-based Switch port.
- [Mass Effect Vita](https://github.com/v-atamanenko/masseffect-vita) — behavioral reference.
- [Mass Effect native ARM](https://github.com/EapRules/masseffect-native-arm) — behavioral and diagnostic reference only; no GPL implementation code is included.

See [docs/LICENSING.md](docs/LICENSING.md) for source provenance and third-party boundaries, and [LICENSE](LICENSE) for the scope of the repository's license.
