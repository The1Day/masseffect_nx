# Mass Effect: Infiltrator — Nintendo Switch port

A homebrew porting project targeting **Mass Effect: Infiltrator (Android, Gamepad edition)** on Nintendo Switch.

The project uses the **android32** runtime for Horizon OS. This repository owns the Mass Effect-specific adapter: game bootstrap, JNI/application glue, assets, input translation, audio adaptation, and compatibility patches.

> **Status: source audit in progress. No successful Switch build or game boot is claimed.**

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
- the game port provides `port_config.h`, `port_setup_plan`, `port_load(apk)`, `port_run()`, game-specific JNI tables and game-specific platform callbacks;
- the Android game library is loaded through the runtime's `so_util` path and generated import table.

We will not create a second ARM loader, Bionic implementation, general JNI runtime, or EGL backend unless source-level evidence proves the selected runtime lacks a required feature.

## Build model

The runtime's 32-bit payload is built as an **NSP**. A separate 64-bit **NRO launcher** carries/installs that payload for the Switch forwarder workflow. A 32-bit payload cannot be launched as a normal NRO by the 64-bit hbloader.

See [Architecture](docs/ARCHITECTURE.md), [Source audit](docs/SOURCE_AUDIT.md), [Boot sequence](docs/BOOT_SEQUENCE.md), [Reference projects](docs/REFERENCE_PROJECTS.md), and [Roadmap](docs/ROADMAP.md).

## Current findings

- `deadspace_nx` pins `android32` at commit `50b352cfcf5979026789c25c85d058f55acb2b62`; use this as the reproducible initial baseline.
- `android32` current upstream `main` is newer, at `4b5e470a494c529ae77cd490c88a91bfe28828f3`. Upgrade only after the baseline port contract is established.
- Mass Effect is not an Android NativeActivity game. The target library is driven by JNI exports and an explicit frame loop.
- The Mass Effect Gamepad build expects its own EA startup sequence, game data, input bridge and AudioCore setup. These are not the Dead Space equivalents.
- The expected game data is external to this repository. No APK, shared library or proprietary assets are committed.

## Repository layout

```text
.
├── docs/
│   ├── ARCHITECTURE.md
│   ├── BOOT_SEQUENCE.md
│   ├── BUILD_STATUS.md
│   ├── REFERENCE_PROJECTS.md
│   ├── ROADMAP.md
│   └── SOURCE_AUDIT.md
├── source/                 # Mass Effect-specific adapter
├── third_party/            # audited external dependencies
└── launcher/               # 64-bit NRO launcher (planned)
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
