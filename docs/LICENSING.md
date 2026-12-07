# Licensing and source provenance

## This repository

The top-level [MIT License](../LICENSE) applies only to original code and documentation authored for this repository. It does not grant rights to third-party software, game content, trademarks, artwork or user-supplied files.

## Third-party components

| Component | Role | Licensing boundary |
|---|---|---|
| [android32](https://github.com/aks796/android32) | Runtime Git submodule | Separate upstream project and license; see its own LICENSE and notices |
| Droid Sans | System font assets | Apache License 2.0; attribution and full license are in `third_party/droid-sans/` |

The repository's MIT license does not replace or override third-party licenses.

## Launcher artwork

`launcher/icon.jpg` is included in this repository and contains official Mass Effect: Infiltrator artwork, including EA / Mass Effect branding and character imagery.

This artwork is not original project material, is not covered by the repository's MIT license, and is not being relicensed by this project. No permission or redistribution license from Electronic Arts is represented or implied. Its presence in the public repository is an acknowledged third-party rights risk. The project does not claim ownership of this artwork.

## Other game files and trademarks

This repository does not distribute:
- commercial APKs or extracted native game libraries;
- campaign data, textures, audio, UI artwork or other proprietary game resources;
- user save data or other files containing personal/device information.

The launcher artwork described above is the explicit exception. Use your own legally obtained game files and keep them outside Git and public build artifacts.

The project is an independent compatibility effort and is not affiliated with, endorsed by, or sponsored by Electronic Arts.

## Future third-party binaries

Every future third-party binary must have a recorded source, exact revision or checksum, license, copyright notice and explicit redistribution decision before it is added to the repository or CI artifacts.
