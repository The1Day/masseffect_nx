# Mass Effect adapter source

This directory is reserved for the Mass Effect-specific adapter.

Planned responsibilities:

- adapter entry point and game lifecycle integration;
- Mass Effect-specific JNI/application bridge code not already supplied by android32;
- EA/engine initialization sequence;
- game-specific resource path handling;
- narrowly scoped compatibility patches;
- translation of Switch/runtime input into the game's expected input model.

Do not add a duplicate ARM32 loader, Bionic layer, general JNI runtime, or EGL/GLES backend here unless the source audit proves that android32 lacks a required capability.

Implementation files and build definitions will be added after the android32 and Dead Space NX integration points have been inspected.
