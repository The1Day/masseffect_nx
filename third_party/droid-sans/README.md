# Droid Sans font source files

These are the Android system-font files bundled into the Mass Effect: Infiltrator Switch launcher. See [NOTICE.md](NOTICE.md) and [LICENSE.txt](LICENSE.txt) for provenance and Apache 2.0 terms.

The fallback TTF is represented by `DroidSansFallback.ttf.b64.00` through `.10`; the launcher build joins and decodes the parts. The two smaller TTFs are stored as their original binary files.

The font files are installed on the SD card under `assets/system_fonts/`. Do not move them into `assets/published/`: that directory is deleted and recreated from the user's `assets.zip`.
