# Droid Sans font notices

These font files are redistributed from [jenskutilek/free-fonts](https://github.com/jenskutilek/free-fonts), whose README states that the repository's fonts are available under the Apache License, Version 2.0. The unmodified upstream `LICENSE.txt` is included alongside these files and is also copied into the launcher's ROMFS.

The TTF name-table records were inspected before import:

| File | Family | Subfamily | Full name | Size |
|---|---|---|---|---:|
| `DroidSans.ttf` | Droid Sans | Regular | Droid Sans | 190,044 bytes |
| `DroidSans-Bold.ttf` | Droid Sans | Bold | Droid Sans Bold | 191,032 bytes |
| `DroidSansFallback.ttf` | Droid Sans Fallback | Regular | Droid Sans Fallback | 3,081,908 bytes |

The TTF copyright name records identify Google Corporation (2006/2007). The files are included byte-for-byte, without font modification or renaming of their internal family records.

Upstream Git blob object IDs:
- `DroidSans.ttf`: `2537cc3aeea190d4877cfe74ec1cadd229a4cead`
- `DroidSans-Bold.ttf`: `7ac04b6f0d8a7e8407ec37445a29ad72d6c43fd3`
- `DroidSansFallback.ttf`: `61460b1f9df674885ff4048253a37ef68e986bae`

The fallback TTF is stored in this source tree as concatenable Base64 parts because its single binary upload exceeds the connected GitHub file-upload limit. `launcher/romfs_extras.sh` concatenates and decodes those parts during the launcher build; the built NRO contains the ordinary binary TTF under its original filename.
