# Mass Effect: Infiltrator for Nintendo Switch

Unofficial homebrew port of the Android Gamepad edition of **Mass Effect: Infiltrator** (2012) to Nintendo Switch. The project uses the shared [android32](https://github.com/aks796/android32) runtime and loads game code and data supplied by the user.

This is an independent compatibility project. It is not affiliated with, endorsed by, or sponsored by Electronic Arts.

## Status

**Experimental — boots into gameplay on tested hardware.**

The port has been launched on a physical Nintendo Switch and gameplay has been reached. Left-stick movement has been verified after correcting the Y axis. The controller mapping follows Nintendo face-button positions: A confirms, B cancels, X and Y provide the remaining game actions.

GitHub Actions builds both the 32-bit payload and the 64-bit NRO launcher. A successful build confirms compilation and packaging only; it does not imply that all game features work on hardware. Full controller coverage, audio, save/load, suspend/resume and long-session stability have not all been verified.

## Requirements

- A Switch with Atmosphère and [sphaira](https://github.com/NaGaa95/sphaira)
- The project's build toolchain and Git submodules.
- Your own legally obtained Android Gamepad edition of Mass Effect: Infiltrator and its corresponding external game data.

This repository does **not** include the commercial APK, native game library, campaign data, textures, audio or other proprietary game resources. The launcher artwork is a separate exception; see [Licensing](docs/LICENSING.md).

## User-provided game data

This port targets the v1.0.58 gamepad build:

```text
lib/armeabi/libMassEffect.so
SHA1 ea58b733d3d267ab639431b50539542faa43f0d0
```

The port reads the Switch system language and selects the matching translation directory. This Gamepad build requests `ENG_US/masseffect.bin` regardless of the system language, so the compatibility layer redirects that exact string-table path to the selected directory under `assets/published/strings/`. Other published resource paths and game data remain unchanged. Available translations are Japanese, English, French, German, Italian, Spanish, Simplified Chinese, Korean and Russian. Region variants use the available translation for their language; unsupported system languages or missing translation files fall back to English. Subtitles can be enabled in the in-game settings menu.

The port expects the Android Gamepad edition and its package-specific published data (assets.zip). The expected external directory is:

```text
Android/data/com.ea.games.meinfiltrator_gamepad/published/
```

Keep the APK and external game data outside this repository. Do not upload them to GitHub or attach them to public issues.

## Installing

1. Copy `meinfiltrator_nx.nro` to `sd:/switch/meinfiltrator_nx/`.
2. Copy your APK (any file name ending in `.apk`) and `assets.zip` into the same folder.
3. In sphaira: **Homebrew › Mass Effect: Infiltrator › Install Forwarder**.
4. Start the new icon on the HOME menu. On first start, the port checks every file in `assets.zip` against its built-in per-file reference manifest, extracts the data, verifies the extracted files, and only then deletes `assets.zip`. This takes a few minutes.

On subsequent starts, the port checks the installed `published/` file sizes and filesystem timestamps against a cache created only after a successful full CRC validation. If one file's metadata changes, it CRC-checks that file; if the cache is missing or invalid, it performs a full per-file CRC check. This avoids reading the entire ~554 MB data set on every launch. Changes made while deliberately preserving both file size and filesystem timestamps cannot be detected by this fast path. If files are missing or damaged, copy the matching original `assets.zip` back into `sd:/switch/meinfiltrator_nx/` and start the icon again; the data will be re-extracted and checked before the archive is removed. ZIP compression, entry order and timestamps inside the archive do not matter, but the contents of every published file must match the expected Android Gamepad build.

To update, replace the NRO in the folder and start the icon: the port updates itself.

To remove it, delete `sd:/switch/meinfiltrator_nx/` and the corresponding title directory under `sd:/atmosphere/contents/`. Identify the title ID from the installed forwarder or its generated `title_id.txt` file, if present.

**Updating from the previous port name `masseffect_nx`:** Put the new `meinfiltrator_nx.nro` in `sd:/switch/meinfiltrator_nx/` and install a new sphaira forwarder for it. On first launch, the runtime automatically moves files and folders from `sd:/switch/masseffect_nx/` into the new directory without overwriting files already present there. The previous NRO is left in the old folder. After confirming the new forwarder works, you can remove that leftover NRO and the old folder if it is empty.

## Controls

| Switch control | Port mapping |
| --- | --- |
| Left stick | Movement |
| Right stick | Generic motion / camera input |
| A | Confirm / accept |
| B | Cancel / back |
| X, Y | Game actions |
| D-pad | Menu navigation / virtual pointer support |

Exact action coverage and menu behavior still require broader hardware testing.

## Building

The project uses [android32](https://github.com/aks796/android32) as a Git submodule.

```sh
git clone --recurse-submodules https://github.com/The1Day/meinfiltrator_nx.git
cd meinfiltrator_nx
./build.sh
sh launcher/build.sh
```

The first command builds the 32-bit payload. The second builds the 64-bit NRO launcher using the shared `devkitpro/devkita64` Docker build environment. GitHub Actions runs both steps and uploads the payload and `launcher/meinfiltrator_nx.nro` together as the `meinfiltrator_nx-build` artifact.

The launcher uses the tracked `launcher/icon.jpg`. This file contains official Mass Effect: Infiltrator artwork and is not covered by the repository's MIT license; see [Licensing](docs/LICENSING.md).

## Project layout

| Path | Purpose |
| --- | --- |
| `source/` | Mass Effect-specific Switch adapter |
| `launcher/` | 64-bit homebrew launcher |
| `runtime/` | Pinned android32 runtime submodule |
| `third_party/droid-sans/` | Apache-2.0 Android system fonts and notices |
| `tools/` | Import-table configuration |
| `docs/` | Architecture, build status and development notes |

## Reporting issues

Before opening an issue, confirm that it is reproducible with the same game edition and the latest build. Include the exact commit or Actions build, Switch model/firmware, homebrew environment and relevant logs with personal or device-identifying information removed.

Do not attach APKs, native libraries, game archives, save files or copyrighted game assets.

## Credits

- [android32](https://github.com/aks796/android32) — shared Horizon ARM32 runtime.
- [Dead Space NX](https://github.com/hazevauks/deadspace_nx) — structural reference for an android32-based Switch port.
- [masseffect-vita](https://github.com/v-atamanenko/masseffect-vita) — reference for some functions.
- [Droid Sans fonts](third_party/droid-sans/README.md) — Apache License 2.0; attribution and license are included.

See [docs/LICENSING.md](docs/LICENSING.md) for the project's licensing boundaries.
