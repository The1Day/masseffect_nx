# Mass Effect: Infiltrator — Nintendo Switch port

A homebrew porting project targeting **Mass Effect: Infiltrator (Android, Gamepad edition)** on Nintendo Switch.

The project is based on the Android ARM32 game binary and aims to reuse the existing **android32** runtime for Horizon OS. The game-specific layer in this repository will adapt Mass Effect startup, JNI integration, platform services, input, and patches to that runtime.

> **Status: early development / architecture and source audit.**
> No successful Nintendo Switch build, game-library load, menu boot, or gameplay milestone is claimed yet.

## Target architecture

```text
Nintendo Switch / Horizon OS
            |
            v
       android32
  (ARM32 Android runtime)
            |
            v
      masseffect_nx
   (Mass Effect adapter)
            |
            v
 Original Android ARM32 game
       library + assets
```

The primary rule is to **reuse android32 for platform/runtime responsibilities** and implement only the Mass Effect-specific integration in this repository. We should not create a parallel ARM loader, Bionic implementation, JNI runtime, or EGL layer unless a source audit demonstrates a concrete missing capability.

See [Architecture](docs/ARCHITECTURE.md), [Reference projects](docs/REFERENCE_PROJECTS.md), and [Roadmap](docs/ROADMAP.md).

## Project principles

- Treat `android32` as the Switch/Horizon ARM32 runtime foundation.
- Use `deadspace_nx` as an implementation reference for structuring a game adapter on top of android32.
- Use `masseffect-vita` as a reference for Mass Effect-specific initialization, compatibility work, and game patches—not as a second runtime to copy wholesale.
- Use the original Android game binary and legally obtained game data supplied by the user; do not commit proprietary APKs, shared libraries, or game assets.
- Record source revisions and build evidence. Do not describe a component as working until it has been built or tested.

## Repository layout

```text
.
├── docs/
│   ├── ARCHITECTURE.md
│   ├── BUILD_STATUS.md
│   ├── REFERENCE_PROJECTS.md
│   └── ROADMAP.md
├── source/                 # Mass Effect-specific adapter (implementation pending)
├── third_party/            # External dependencies / submodules (not populated yet)
├── .gitignore
└── README.md
```

## Build status

The initial repository commit contains project documentation only. The exact android32 integration point, dependency revisions, toolchain configuration, and build commands must be confirmed against the checked-out source trees before implementation begins.

See [Build status](docs/BUILD_STATUS.md) for the current verification record.

## References

- [android32](https://github.com/aks796/android32)
- [Dead Space NX](https://github.com/hazevauks/deadspace_nx)
- [Mass Effect Vita port](https://github.com/v-atamanenko/masseffect-vita)
- [Mass Effect Infiltrator Revived](https://github.com/RedMemories/MassEffectInfiltratorRevived)
- [Mass Effect native ARM research port](https://github.com/EapRules/masseffect-native-arm)
- [Modern Combat 4 NX](https://github.com/Kaays/mc4_nx)

This repository is an independent community porting effort and is not affiliated with or endorsed by Electronic Arts.
