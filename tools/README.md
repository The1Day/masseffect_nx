# Donor analysis and import generation

The import table must be generated from the exact user-provided game library. Do not copy the Dead Space import table or hand-write a speculative set of imports.

After the runtime submodule is initialized and the donor APK has been extracted locally:

```sh
mkdir -p /tmp/masseffect-libs
unzip -j /path/to/MASS-EFFECT-APK-1.0.58.apk 'lib/armeabi/*' -d /tmp/masseffect-libs
python3 runtime/tools/gen_imports.py --libs /tmp/masseffect-libs
python3 runtime/tools/gen_imports.py
python3 runtime/tools/gen_imports.py --check
```

The generator scans the pinned runtime plus this port's source files for available shims and compares them with the target module's undefined dynamic symbols. Any strong import without an implementation is a build-time error.

The checked-in `source/imports.c` is currently an empty scaffold only. It must be regenerated and reviewed against the exact donor before attempting to load the game library. Never commit the APK or `libMassEffect.so`.
