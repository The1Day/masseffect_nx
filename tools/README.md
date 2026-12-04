# Donor analysis and import generation

The import table is generated from a locally supplied Android Gamepad donor. Do not copy another game's import table or hand-write a speculative import set.

## Inputs

- `tools/imports_needed.txt` — undefined dynamic symbol names and weak-binding flags from the target ARM32 ELF.
- `tools/imports.cfg` — explicit import handling and ABI-compatible passthrough declarations.
- `tools/audit_donor.py` — local APK/ELF and external-data audit helper.

The donor APK, `libMassEffect.so` and external game data are not stored in this repository.

## Validate and generate

From the repository root:

```sh
python3 runtime/tools/gen_imports.py --port . --check
python3 runtime/tools/gen_imports.py --port .
```

The root `build.sh` runs the generator before invoking the runtime's Docker build. CI runs `--check` as a separate gate. Unresolved strong imports stop the build.

If the donor version changes, rerun the local audit, regenerate the symbol cache and review the import delta before building. Keep donor files and full audit reports outside Git.
