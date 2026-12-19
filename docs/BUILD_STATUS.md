# Build and hardware status

Updated: 2026-12-19

## Confirmed on hardware

- The port launches on a physical Nintendo Switch and reaches gameplay.
- Left-stick forward/back movement was verified after correcting the Y-axis direction.
- Nintendo face-button placement is implemented: A confirms and B cancels.
- Russian localization is displayed correctly when the Switch system language is Russian.
- French localization is displayed correctly when the Switch system language is French.
- The published-data validation cache skips the full CRC scan on subsequent launches when file metadata is unchanged.

## Build

GitHub Actions validates donor import coverage, builds the 32-bit payload, then builds the 64-bit NRO launcher through the shared android32 launcher script and the `devkitpro/devkita64` Docker image. The workflow verifies that the payload files and `launcher/meinfiltrator_nx.nro` exist before uploading them together as the `meinfiltrator_nx-build` artifact.

The 0.1.2 change set completed the GitHub Actions build successfully. A successful build confirms compilation and packaging only; it does not imply that all game features work on hardware.

The launcher uses the tracked `launcher/icon.jpg` artwork. That artwork is official Mass Effect: Infiltrator material and is not covered by the repository's MIT license; see [LICENSING.md](LICENSING.md).

## Known limitations and unverified areas

- Japanese, German, Italian, Spanish, Simplified Chinese and Korean localization mappings are implemented but have not all been independently verified on hardware.
- Native Switch touchscreen forwarding is implemented but did not work in the latest hardware test.
- Complete button/action coverage and all menu transitions are not verified.
- Audio playback and focus-loss behavior need further hardware testing.
- Save/load, suspend/resume, docked mode and long-session stability are not fully verified.
- A complete play-through has not been performed.

## Game files

The repository does not distribute the commercial APK, native game library or external game data. Use legally obtained copies and keep them outside Git and public build artifacts.
