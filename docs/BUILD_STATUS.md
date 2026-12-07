# Build and hardware status

Updated: 2026-12-08

## Confirmed on hardware

- The port launches on a physical Nintendo Switch and reaches gameplay.
- Left-stick forward/back movement was verified after correcting the Y-axis direction.
- Nintendo face-button placement is implemented: A confirms and B cancels.

## Build

The GitHub Actions workflow validates donor import coverage and builds the 32-bit payload. The latest recorded workflow run completed successfully.

The 64-bit NRO launcher is built separately with `sh launcher/build.sh`. It uses the tracked `launcher/icon.jpg` artwork. That artwork is official Mass Effect: Infiltrator material and is not covered by the repository's MIT license; see [LICENSING.md](LICENSING.md).

A successful build confirms compilation and packaging only; it does not imply that all game features work on hardware.

## Known limitations and unverified areas

- Native Switch touchscreen forwarding is implemented but did not work in the latest hardware test.
- Complete button/action coverage and all menu transitions are not verified.
- Audio playback and focus-loss behavior need further hardware testing.
- Save/load, suspend/resume, docked mode and long-session stability are not fully verified.
- A complete play-through has not been performed.

## Game files

The repository does not distribute the commercial APK, native game library or external game data. Use legally obtained copies and keep them outside Git and public build artifacts.
