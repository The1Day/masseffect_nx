# Licensing and source provenance

## This repository

The top-level [MIT License](../LICENSE) applies only to original code and documentation authored for this repository. It does not grant rights to third-party software, game content, trademarks, artwork or user-supplied files.

## Runtime and references

| Component | Role | Licensing boundary |
|---|---|---|
| [android32](https://github.com/aks796/android32) | Runtime Git submodule | Separate upstream project and license; see its own LICENSE and notices |
| [Dead Space NX](https://github.com/hazevauks/deadspace_nx) | Structural/integration reference | Reference only unless a specific reuse is documented |
| [Mass Effect Vita](https://github.com/v-atamanenko/masseffect-vita) | Behavioral reference | Reference only unless a specific reuse is documented |
| [Mass Effect native ARM](https://github.com/EapRules/masseffect-native-arm) | Behavioral and diagnostic reference | GPL-3.0; no implementation code from this project is included |

Reference links do not imply that the referenced projects or their authors endorse this port.

## Game files and assets

Do not commit or distribute:
- commercial APKs or extracted native game libraries;
- campaign data, textures, audio, UI artwork or other game resources;
- user save data or other files containing personal/device information.

Use your own legally obtained game files and keep them outside Git and public build artifacts.

## Fonts and other binary assets

The experimental bundled Droid Sans files have been removed pending verification of the exact font artifacts' provenance and redistribution terms. Do not reintroduce those files or generated encodings until their rights and required notices have been checked against the original upstream source.

Every future third-party binary must have a recorded source, exact revision or checksum, license, copyright notice and explicit redistribution decision before it is added to the repository or CI artifacts.
