# Donor analysis and import generation

The import table is generated from the user's exact, locally audited donor. Do not copy the Dead Space import table or hand-write a speculative import set.

## Current donor cache

`tools/imports_needed.txt` records 395 undefined dynamic symbols extracted from the user's local ELF audit report. It stores only symbol names and weak-binding bits; it contains no APK, native library or game asset data.

The pinned generator reads:
- this port's `tools/imports.cfg`;
- this port's `tools/imports_needed.txt`;
- the sources built by the pinned android32 runtime plus this port's own source files.

From the repository root:

```sh
python3 runtime/tools/gen_imports.py --port . --check
python3 runtime/tools/gen_imports.py --port .
```

The root `build.sh` runs the generator before invoking the runtime's Docker build. CI also runs `--check` as a separate gate. Any strong non-GL import without a shim or declared ABI-compatible passthrough stops the build.

## Current coverage

The generator reports 177 `gl*` imports delegated to android32's GL resolver and 218 non-GL imports. The initial run found 12 missing symbols. This port now supplies the following ten narrow shims in `source/me_compat.c`:

- Bionic legacy atomics: `__atomic_cmpxchg`, `__atomic_dec`, `__atomic_inc`, `__atomic_swap`;
- Bionic math: `__isinf`;
- Bionic stdio: `fwide`, including conversion of the three `__sF` sentinels;
- Bionic pthread attributes: `pthread_attr_setstack` (explicitly reports `ENOSYS` for caller-owned stacks because the pinned generic thread-create API cannot use one);
- in-process mutex attribute compatibility: `pthread_mutexattr_setpshared`;
- Bionic data symbols: `timezone`, `tzname`, initialized from Horizon's user time zone.

`sbrk` and `wcscpy` are declared in `tools/imports.cfg` as newlib passthroughs. They have matching 32-bit ARM signatures/semantics for the use expected by this donor.

Never commit the APK or `libMassEffect.so`. If the donor changes, regenerate `tools/imports_needed.txt` from the new ELF using the audit tool and review the import delta.
