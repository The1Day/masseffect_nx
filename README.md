# Mass Effect: Infiltrator — Nintendo Switch port

A homebrew porting project targeting **Mass Effect: Infiltrator (Android, Gamepad edition)** on Nintendo Switch.

The project uses the **android32** runtime for Horizon OS. This repository owns the Mass Effect-specific adapter: game bootstrap, JNI/application glue, assets, input translation, audio adaptation, and compatibility patches.

> **Status: generic 32-bit NSP scaffold builds in CI. The game adapter does not yet load Mass Effect. No Switch device boot or gameplay is verified.**

## Target architecture

```text
Nintendo Switch / Horizon OS
            |
            v
       android32 runtime
       (runtime/ submodule)
            |
            v
       masseffect_nx
       (game adapter)
            |
            v
 Original Android ARM32 game
    library + user-provided data
```

The reusable integration contract is the one used by Dead Space NX:
- shared runtime owns the common Horizon/ARM32 environment, Bionic compatibility, JNI core, library loading, EGL/GLES and platform services;
- the game port provides `port_config.h`, `port_setup_plan`, `port_load(apk)`, `port_run()`, game-specific JNI tables and callbacks;
- the Android game library is loaded through the runtime's `so_util` path and generated import table.

We will not create a second ARM loader, Bionic implementation, general JNI runtime, or EGL backend unless source-level evidence proves the selected runtime lacks a required feature.

## Build model and current CI result

The runtime's 32-bit payload is built as an **NSP**. A separate 64-bit **NRO launcher** carries/installs that payload for the Switch forwarder workflow. A 32-bit payload cannot be launched as a normal NRO by the 64-bit hbloader.

The generic 32-bit NSP scaffold has successfully compiled and linked in GitHub Actions:

- [Successful CI run](https://github.com/The1Day/masseffect_nx/actions/runs/47043418711)
- [Build artifacts](https://github.com/The1Day/masseffect_nx/actions/runs/47043418711/artifacts)

This proves the pinned runtime, port entry-point shell and basic toolchain configuration can produce an NSP. It does **not** prove that `libMassEffect.so` loads, that the game initializes, or that the result runs on Switch. The current `port_run()` intentionally stops with a diagnostic, and `source/imports.c` is still empty. The launcher NRO is not built yet; the build is skipped until a launcher icon is supplied.

## Current findings

- `runtime/` is pinned to android32 commit `50b352cfcf5979026789c25c85d058f55acb2b62`, matching the runtime gitlink in Dead Space NX.
- Current android32 upstream `main` is newer, at `4b5e470a494c529ae77cd490c88a91bfe28828f3`. Upgrade only after the baseline port contract is established.
- Mass Effect is not an Android NativeActivity: the port owns the frame loop and calls JNI exports such as `NativeOnCreate`, `NativeOnSurfaceCreated` and `NativeOnDrawFrame`.
- The Vita and Linux Mass Effect references differ on AudioCore initialization timing. The discrepancy and the initial Switch hypothesis are documented in [Boot sequence](docs/BOOT_SEQUENCE.md).
- The expected game data is external to this repository. No APK, shared library or proprietary assets are committed.

## Repository layout

```text
.
├── .github/workflows/build.yml
├── docs/
│   ├── ARCHITECTURE.md
│   ├── BOOT_SEQUENCE.md
│   ├── BUILD_STATUS.md
│   ├── LICENSING.md
│   ├── REFERENCE_PROJECTS.md
│   ├── ROADMAP.md
│   ├── SOURCE_AUDIT.md
│   └── SWITCH_RUNTIME_INTERFACES.md
├── launcher/               # 64-bit NRO launcher
├── runtime/                # pinned android32 git submodule
├── source/                 # Mass Effect-specific adapter
├── third_party/
├── tools/                  # donor import generation and APK/asset audit
├── Makefile                # 32-bit NSP payload
└── build.sh
```

## Project principles

- Reuse android32's runtime facilities instead of duplicating them.
- Treat Dead Space NX as a structural reference, not a source of Mass Effect-specific code or constants.
- Use the Mass Effect Vita port for its game-specific initialization and compatibility workarounds; do not transplant VitaSDK backends.
- Use the Linux ARM port for behavioral and diagnostic comparison only. It is GPL-3.0; no Linux-port implementation code is copied into this repository.
- Never commit proprietary APKs, game shared libraries, or user game data.
- Record exact upstream revisions and build evidence. Do not call a milestone complete without a reproducible test.

## Reference projects

- [android32](https://github.com/aks796/android32)
- [Dead Space NX](https://github.com/hazevauks/deadspace_nx)
- [Mass Effect Vita](https://github.com/v-atamanenko/masseffect-vita)
- [Mass Effect native ARM](https://github.com/EapRules/masseffect-native-arm)

This repository is an independent community porting effort and is not affiliated with or endorsed by Electronic Arts.
