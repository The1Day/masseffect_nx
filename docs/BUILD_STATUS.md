# Build and hardware status

Updated: 2026-12-04

## Verified

- GitHub Actions run [#144](https://github.com/The1Day/masseffect_nx/actions/runs/47251097691) completed successfully for the 32-bit payload and 64-bit launcher.
- The port launches on a physical Nintendo Switch and reaches gameplay.
- Left-stick forward/back movement was tested on hardware after correcting the Y-axis direction.
- The controller face-button mapping was implemented for Nintendo positions: A confirms, B cancels, X/Y map to the remaining game actions.

## Not yet verified or known to be incomplete

- Native Switch touchscreen forwarding is implemented in source but did not work in the latest hardware test.
- Full button/action coverage has not been confirmed.
- Audio playback and lifecycle behavior require hardware validation.
- Save/load, suspend/resume, docked mode and long-session stability need testing.
- A complete play-through has not been performed.

## Build versus runtime evidence

A successful CI build proves that the configured targets compile and link. It does not prove that every game subsystem works on hardware. Hardware claims above are limited to the tests explicitly recorded.

## Game files

The repository does not distribute the commercial APK, native game library or external game data. Use legally obtained copies and keep them outside Git.
