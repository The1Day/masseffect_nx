# Licensing and source provenance

This repository is an independent port. Keep attribution and license terms with every external implementation that is copied or adapted.

| Project | License observed | Policy in this repository |
|---|---|---|
| android32 | MIT | Use as the runtime submodule and follow its license/notice |
| Dead Space NX | MIT | Use as an integration/structure reference; preserve attribution if code is reused |
| Mass Effect Vita | MIT | Use for game-specific behavioral reference; preserve attribution if code is reused |
| Mass Effect native ARM | GPL-3.0 | Use as behavioral/diagnostic reference only; no implementation code is copied |

The Linux ARM project is GPL-3.0. Do not copy or adapt its implementation code into this repository without an explicit licensing decision and compliance plan. Its documented behavior, symbol names and diagnostic observations may be used to guide independent implementation, with source attribution in the relevant engineering notes.

Do not commit EA APKs, native libraries, textures, audio, campaign data or other proprietary game files. User-provided game data must remain outside Git and outside release packages.
