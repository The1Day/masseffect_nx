# Mass Effect: Infiltrator — Nintendo Switch port

Independent homebrew porting project targeting **Mass Effect: Infiltrator, Android Gamepad edition (ARM32 / armeabi)** on Nintendo Switch.

The port reuses the shared **android32** runtime for Horizon OS. This repository contains the game-specific loader adapter, JNI/EA startup, external asset handling, AudioTrack bridge, GLES2 renderer, Switch controller input and frame loop.

> **Current status:** the port loads its ARM32 module, completes JNI/EA startup, creates the EGL surface and enters the frame loop on Switch. The current Atmosphère crash dump identifies a FreeType failure while the game requests Android's missing `/system/fonts/DroidSans.ttf`. `main` now redirects Android system-font requests to the game's supplied `EurostileLTStd.ttf` fallback and checks that font during asset setup. The redirect is committed but still needs a new hardware run; the main menu, gameplay and save/load are **not yet verified**.

## Architecture

```text
Nintendo Switch / Horizon OS
            |
            v
       android32 runtime
       (runtime/ submodule)
            |
            v
       masseffect_nx adapter
       - ARM32 ELF load / relocations
       - JNI + EA subsystem startup
       - AssetManager / external data
       - AudioTrack -> 48 kHz audout
       - EGL / GLES2 renderer
       - Switch buttons, sticks and menu pointer
       - NativeOnDrawFrame loop
            |
            v
 Original libMassEffect.so + user-supplied game data
```

The shared runtime owns the generic ARM32 environment, Bionic compatibility, JNI core, ELF loader, EGL/GLES backend and Horizon services. This port does not implement a second ARM loader or a second JNI/EGL runtime.

The runtime submodule is pinned to android32 commit `50b352cfcf5979026789c25c85d058f55acb2b62`.

## Latest build

- **Last successful main baseline:** `8c3cc71b449eb2a9d4b70f59cd66b98f26711d6d`
- **CI:** [Run #97 — successful](https://github.com/The1Day/masseffect_nx/actions/runs/47220554718)
- **Artifact:** [masseffect_nx-build](https://github.com/The1Day/masseffect_nx/actions/runs/47220554718/artifacts)
- **Artifact ID:** `15782310717`
- **Artifact size:** 6,503,413 bytes

The Android system-font redirect, missing JNI delegate handlers and fallback-font validation were committed after this baseline. Their current `main` build is being checked separately.
- **Artifact contents:** 32-bit `masseffect_nx.nsp` and 64-bit launcher `masseffect_nx.nro`

The workflow validates the donor audit utility and generated import coverage, builds the libnx32 and Mesa32 dependencies, compiles/links the 32-bit payload, builds the 64-bit launcher and uploads the outputs.

This is a successful **cross-build** only. No physical-console load, game initialization, first frame, audio output or gameplay test has been recorded.

## Bring-up implemented so far

- **Native module:** stages the ARM32 library with android32 `so_util`, relocates it, resolves the import table, finalizes the image, runs constructors and calls `JNI_OnLoad`.
- **EA/JNI startup:** initializes EASP, EAThread, EAIO and EAMIO through the donor exports. All three EAMIO directory getters share a tested writable directory, selected from `saves`, `data/files` or `external/files`.
- **Assets:** extracts `assets/EAMCore.ini` from the APK and the package-specific `published/` tree from a user-provided external ZIP. The JNI asset bridge provides open, openFd, read, skip, close, list and AssetFileDescriptor length operations. Both relative and absolute Android external-storage paths are normalized to the extracted tree. Android `/system/fonts/*` requests are redirected to the title's own `EurostileLTStd.ttf`; setup validates that the fallback file is present and has the expected size.
- **Audio:** provides the donor's AudioTrack constructor and write overloads, with a bounded PCM16 ring and 44.1-to-48 kHz conversion feeding android32 audout. Calls the donor's AudioCore initializer before NativeOnCreate.
- **Graphics:** creates an EGL GLES2 context on the default Switch window and presents frames through the android32 GL layer. A small GLES2 menu pointer overlay is drawn after the game frame.
- **Input:** translates Switch buttons to the Android key codes expected by this Gamepad binary, routes both sticks through its generic-motion JNI export and uses touchscreen pointer events for the d-pad menu cursor.
- **Lifecycle:** runs NativeOnCreate, NativeOnSurfaceCreated and NativeOnDrawFrame in a Switch applet loop; includes a guarded orientation-completion handshake before the first HID events, releases input and pauses audio on focus loss, and releases AudioCore/audout on exit.

All of the above is source/build verified. Runtime behavior is still unverified on console.

## User-provided game data

The port does not include the commercial APK, native library or game resources. Supply your own files.

Copy the Android Gamepad APK and the external `assets.zip` into:

```text
/switch/masseffect_nx/
    <your-game.apk>
    assets.zip
```

The ZIP must contain the package-specific directory:

```text
Android/data/com.ea.games.meinfiltrator_gamepad/published/
```

The setup stage extracts this content into the port's game directory. The supplied archive is not part of the Git repository or build artifact.

## Donor audit notes

The user's local donor audit identified an ARM32 ELF and a matching critical-region fingerprint against the native-ARM reference. The full-file SHA-256 differs from that reference, so the port deliberately does not enable raw offset patches solely from the whole-file identity. The 43-region critical fingerprint matches, but this does not prove every offset assumption or every runtime dependency.

The supplied audit also found the expected external archive layout (1,180 published files) and confirmed the two sentinel resources used by the setup validator. The APK manifest was not parsed by that local audit; the shared runtime reads the manifest at launch and checks its package name.

## Current crash analysis and verification gaps

The latest Atmosphère dump reports a Data Abort at donor offset `0x5F81E4`, inside `FT_Request_Size`. The saved return address maps to `im::FreeTypeFont::C1(const char*, float)` immediately after `FT_Set_Char_Size`; the constructor was called by `im::IFont::CreateDefaultFont()`, which hard-codes `/system/fonts/DroidSans.ttf`. That Android system font is not present on Switch. The port now maps all `/system/fonts/*` paths to the game's `assets/published/fonts/EurostileLTStd.ttf`, following the path-handling approach in the native-ARM reference. The code fix is build- and hardware-retest pending.

1. Verify the fallback-font redirect opens successfully and gets past the EA splash.
2. Confirm the first non-black rendered game frame and main menu.
3. Confirm the external published data is read correctly by the game's own resource loader.
4. Confirm AudioCore playback and real controller input.
5. Test menu flow, first mission, saves, pause/resume and longer sessions.

The next useful test is a run on the Switch with the user's APK and ZIP in the folder above, followed by inspection of `/switch/masseffect_nx/debug.log`. Until that exists, the port should be described as **buildable with game-specific bring-up implemented**, not as booting or playable.

## Reference projects and licensing

- [android32](https://github.com/aks796/android32) — shared runtime
- [Dead Space NX](https://github.com/hazevauks/deadspace_nx) — structural port reference
- [Mass Effect Vita](https://github.com/v-atamanenko/masseffect-vita) — game-specific behavior reference
- [Mass Effect native ARM](https://github.com/EapRules/masseffect-native-arm) — behavior and diagnostics reference

The Linux native-ARM repository is GPL-3.0; its implementation code is not copied into this project. Reference-derived behavior is independently implemented. The project is not affiliated with or endorsed by Electronic Arts.
