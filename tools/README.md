# Import table

The import table is generated for the Android Gamepad build targeted by this port. Do not copy another game's import table or hand-write a speculative import set.

## Files

- `imports_needed.txt` — undefined dynamic symbol names and weak-binding flags required by the target ARM32 module.
- `imports.cfg` — explicit import handling and ABI-compatible passthrough declarations.

The APK, native library and external game data are user-supplied inputs. They are not stored in this repository. The repository does not include a donor-audit utility or donor binaries.

## Validate and generate

From the repository root:

```sh
python3 runtime/tools/gen_imports.py --port . --check
python3 runtime/tools/gen_imports.py --port .
```

The root `build.sh` runs the generator before invoking the runtime's Docker build. CI runs `--check` as a separate gate. Unresolved strong imports stop the build.

If the target game build changes, regenerate the symbol cache from the locally supplied native library and review the import delta before building. Keep the APK, native library, full audit reports and proprietary data outside Git.
