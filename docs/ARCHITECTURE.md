# Target architecture

## 1. Goal

Run the Android ARM32 build of Mass Effect: Infiltrator on Nintendo Switch while keeping the platform runtime in **android32** and keeping this repository focused on game-specific adaptation.

The target is the Android **Gamepad** edition. Exact APK identity, ABI metadata, imported symbols, and asset layout must be revalidated from the actual user-provided files before they become implementation assumptions.

## 2. Runtime layering

```text
+-------------------------------------------+
| Nintendo Switch / Horizon OS              |
+-------------------------------------------+
                     |
                     v
+-------------------------------------------+
| android32                                 |
| ARM32 execution and Android compatibility|
| Runtime/platform services                 |
+-------------------------------------------+
                     |
                     v
+-------------------------------------------+
| masseffect_nx adapter                     |
| - game bootstrap and lifecycle            |
| - Mass Effect JNI/application glue        |
| - game-specific platform mappings         |
| - input translation                       |
| - Mass Effect compatibility patches       |
+-------------------------------------------+
                     |
                     v
+-------------------------------------------+
| Original Android ARM32 game code + assets |
+-------------------------------------------+
```

This is the intended ownership model. The precise interfaces exposed by android32 are not yet audited in this repository; the diagram does not imply that every Android API used by the game is already supported.

## 3. Component ownership

| Area | Intended owner | Work in this repository |
|---|---|---|
| Horizon/Switch application entry and platform integration | android32 / Switch-side shell | Integrate through the supported project interface |
| ARM32 loading and execution | android32 | No duplicate loader |
| Bionic/libc compatibility | android32 | Add only narrowly scoped missing shims if demonstrated necessary |
| JNI runtime and common Android compatibility | android32 | Add Mass Effect-specific JNI registrations/bridge behavior |
| EGL/GLES path | android32 | Verify required GLES/EGL calls and extensions; add no parallel graphics stack by default |
| Audio platform backend | android32 | Adapt Mass Effect/EA audio initialization to the available backend |
| EA/Game initialization sequence | Mass Effect adapter | Port and validate game-specific startup sequence |
| Game compatibility patches | Mass Effect adapter | Port selectively from the Vita reference and validate on target |
| Controller/touch mapping | Mass Effect adapter + runtime input facilities | Translate Switch controls into the game's expected input model |
| Game code and data | Original Android release | User-supplied; not committed to this repository |

## 4. Reference-project boundaries

### Dead Space NX

Use as the principal structural reference for an Android32-backed Nintendo Switch game port: application organization, runtime integration patterns, build integration, and controller adaptation.

Do not assume its interfaces or file layout are identical to the Mass Effect requirements. Inspect the actual checked-out revision before copying or adapting code.

### android32

This is the runtime foundation. First determine its current build integration, exported interfaces, submodule/dependency requirements, and supported Android compatibility surface. Prefer the runtime's existing facilities over local reimplementations.

### Mass Effect Vita

Use as the game-specific technical reference:
- Mass Effect/EA initialization order;
- game-specific JNI/application glue;
- resource and asset expectations;
- known compatibility workarounds and patches;
- game input behavior where relevant.

Vita-specific APIs and backends (for example, VitaSDK kernel, controller, audio, and graphics APIs) are not portable and must not be copied as if they were Horizon APIs.

### Other references

- `MassEffectInfiltratorRevived`: supplementary game-specific research.
- `masseffect-native-arm`: supplementary diagnostics and comparison for Android ARM startup behavior; not the Switch runtime foundation.
- `mc4_nx`: additional Android32-on-Switch integration example where useful.

## 5. Startup sequence

The exact sequence must be recovered from source and verified against the target runtime. At a high level, implementation will need to:

1. Start the android32-backed application environment.
2. Resolve and load the original game library using android32's supported mechanism.
3. Provide required application, JNI, and platform services.
4. Reproduce the game's required EA/engine initialization order.
5. Mount or expose the expected game data paths.
6. Initialize graphics, audio, and input through the existing runtime backends.
7. Enter the game's lifecycle/frame loop using the supported integration model.

Do not reorder EAIO or other engine startup calls based on guesswork. Record the exact call sequence and evidence in the implementation notes once the source is audited.

## 6. Design constraints

- One ARM32 runtime, not two.
- One owner for each low-level platform responsibility.
- No proprietary APKs, game shared libraries, or copyrighted game data in Git.
- Keep game-specific patches isolated and documented with their reason and source.
- Avoid broad compatibility hacks until an observed failure is reproducible.
- Keep the project buildable in small increments; do not claim a milestone without logs or a reproducible test.

## 7. Open architecture questions

- What exact adapter/API does the selected android32 revision expose to game ports?
- How does Dead Space NX wire its game-specific library and Android/JNI calls into android32?
- Which JNI methods, Android services, EGL/GLES features, and audio functions does this Mass Effect release actually require?
- What is the exact EA initialization order for this release?
- Which Vita patches are genuinely game-specific and which are Vita backend workarounds?
- What game data directories and files are required at runtime?
