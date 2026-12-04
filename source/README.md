# Mass Effect Switch adapter

This directory contains the game-specific adapter for the android32 Horizon runtime.

## Responsibilities

- Define the runtime setup plan and load the target ARM32 game module.
- Register Mass Effect-specific JNI classes, methods and compatibility shims.
- Initialize the EA subsystems and game lifecycle.
- Expose user-provided APK and external game data through the runtime asset interfaces.
- Adapt AudioTrack/AudioCore and Switch controller input.

Generic ARM32 loading, JNI core, EGL/GLES and Horizon services belong to the pinned `runtime/` submodule. Do not duplicate those layers here without a verified runtime gap.

## Import table

`imports.c` is generated from `tools/imports_needed.txt` by the pinned android32 generator. Do not edit generated import bindings by hand.

See the repository root README for build and user-data requirements.
