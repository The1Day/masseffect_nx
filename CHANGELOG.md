# Changelog

## 0.1.2.1 — 2026-12-19

### Changed
- Renamed the Switch port identity, payload, NRO, build artifact and SD-card directory from `masseffect_nx` to `meinfiltrator_nx`.
- Updated repository links and build/install documentation to use `https://github.com/The1Day/meinfiltrator_nx`.
- Added automatic migration of user files from `/switch/masseffect_nx/` to `/switch/meinfiltrator_nx/` on first launch after updating. The previous NRO is left in place; install a new sphaira forwarder for `meinfiltrator_nx.nro`.

### Compatibility
- The game title, Android package ID and program ID remain unchanged.

## 0.1.2 — 2026-12-19

### Added
- Automatic game-language selection from the Nintendo Switch system language.
- Locale mapping for the translations included with the Android Gamepad data: Japanese, English, French, German, Italian, Spanish, Simplified Chinese, Korean and Russian.
- A canonical per-file manifest for the published game data, recording relative paths, sizes and CRC32 checksums.

### Changed
- The Gamepad build's fixed `ENG_US/masseffect.bin` request is redirected to the selected locale's string table. Other published resource paths are left unchanged.
- First-run installation validates the complete `assets.zip` file set against the canonical manifest, checks available storage, extracts the published data, then validates the extracted files before removing the archive.
- Subsequent launches use a validation cache based on file metadata. Unchanged files skip the full CRC scan; files whose metadata changes are checked individually, while an absent or invalid cache triggers full validation.
- APK assets and bundled system fonts are installed with integrity checks.

### Hardware verification
- Russian localization confirmed on a physical Nintendo Switch.
- French localization confirmed on a physical Nintendo Switch.
- Repeated launch after published-data validation uses the fast validation path.
- GitHub Actions completed the 32-bit payload and 64-bit NRO launcher build successfully for this change set.

### Notes
- The port remains experimental. Full gameplay coverage, complete controller/action mapping, audio and lifecycle behavior, save/load, docked mode and long-session stability are not yet fully verified.
- Japanese, German, Italian, Spanish, Simplified Chinese and Korean locale mappings are implemented but have not all been independently confirmed on hardware.
- The published-data fast path relies on file metadata to detect changes between launches. Deliberately modified contents that preserve both file size and filesystem timestamps may evade that fast check; a full CRC pass is performed when the cache is missing or invalid.
- Commercial game files are not included in this repository.
