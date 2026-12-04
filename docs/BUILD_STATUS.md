# Build and hardware status

Updated: 2026-12-04

## Confirmed on hardware

- The port launches on a physical Nintendo Switch and reaches gameplay.
- Left-stick forward/back movement was verified after correcting the Y-axis direction.
- Nintendo face-button placement is implemented: A confirms and B cancels.

## Build

The GitHub Actions workflow validates the donor import table and builds the 32-bit payload. The 64-bit NRO launcher is not built in CI because the repository intentionally does not distribute the original game's icon artwork. To build the launcher locally, supply an original `launcher/icon.jpg` (ignored by Git) and run `sh launcher/build.sh`.

A successful build confirms compilation and packaging only; it does not imply that all game features work on hardware.

## Known limitations and unverified areas

- Native Switch touchscreen forwarding is implemented but did not work in the latest hardware test.
- Complete button/action coverage and all menu transitions are not verified.
- Audio playback and focus-loss behavior need further hardware testing.
- Save/load, suspend/resume, docked mode and long-session stability are not fully verified.
- A complete play-through has not been performed.

## Game files

The repository does not distribute the commercial APK, native game library or external game data. Use legally obtained copies and keep them outside Git and public build artifacts.
