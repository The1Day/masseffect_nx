# Mass Effect: Infiltrator — Nintendo Switch port

Independent homebrew porting project targeting **Mass Effect: Infiltrator, Android Gamepad edition (ARM32 / armeabi)** on Nintendo Switch.

The port reuses the shared **android32** runtime for Horizon OS. This repository contains the game-specific loader adapter, JNI/EA startup, external asset handling, AudioTrack bridge, GLES2 renderer, Switch controller input and frame loop.

> **Current status:** the port loads its ARM32 module, completes JNI/EA startup, creates the EGL surface and enters the frame loop on Switch. The previous hardware run still crashes in `EA::Text::Typesetter::UpdateFontSelection()` when `FontServer::GetFont()` returns `NULL`. The current implementation branch replaces the Eurostile system-font workaround with the original Droid Sans Regular, Bold and Fallback files, installs them from the launcher NRO into a separate `assets/system_fonts/` directory, and maps Android font paths while preserving each filename. The original APK `TextStyles_android.css` is no longer rewritten. This source change still needs a fresh CI build and a new hardware run; the main menu, gameplay and save/load remain **unverified**. Five `bad method ID 0x0` warnings remain a separate unresolved issue.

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

## Latest successful build baseline

- **Main commit:** `502a13ddb7fd7096ac78789b1017849d0dd35b52`
- **CI:** [Run #130 — successful](https://github.com/The1Day/masseffect_nx/actions/runs/47239525659)
- **Artifact:** [masseffect_nx-build](https://github.com/The1Day/masseffect_nx/actions/runs/47239525659/artifacts)
- **Artifact ID:** `15791012042`
- **Artifact size:** 6,509,710 bytes
- **Artifact contents:** 32-bit `masseffect_nx.nsp` and 64-bit launcher `masseffect_nx.nro`

Run #130 belongs to the previous Eurostile-sidecar implementation. It does not contain the Droid Sans ROMFS import or the new filename-preserving font bridge described below. The new branch must produce its own CI artifact before it can be tested on hardware.

## Bring-up implemented so far

- **Native module:** stages the ARM32 library with android32 `so_util`, relocates it, resolves the import table, finalizes the image, runs constructors and calls `JNI_OnLoad`.
- **EA/JNI startup:** initializes EASP, EAThread, EAIO and EAMIO through the donor exports. The setup stage augments dex-derived `classes.txt` with port-owned Java shim classes that are absent from the APK. Implements `com/ea/games/Util.getPackage()`, `getContentPath()` and `getTotalMemory()`, plus the separate EASP virtual-keyboard delegate contract. The APK DEX already contains `com/ea/blast/MainActivity`; the five `bad method ID 0x0` warnings seen on hardware are still under investigation and are not currently attributed to that class. All three EAMIO directory getters share a tested writable directory.
- **Assets and fonts:** extracts `assets/EAMCore.ini` and the complete APK `assets/` tree, plus the package-specific `published/` tree from a user-provided external ZIP. The JNI asset bridge provides open, openFd, read, skip, close, list and AssetFileDescriptor length operations. The launcher NRO carries Droid Sans Regular, Bold and Fallback; setup copies them into `assets/system_fonts/`, separate from the replaceable `assets/published/` tree, and validates each file by size and CRC. `port_path_fixup()` exposes that directory at `/system/fonts/` while preserving requested filenames. The APK's original `TextStyles_android.css` is served unchanged. EASP's two incorrect `resource_Android.cfg` lookup paths are mapped to the actual APK location. Absolute `sdmc:/switch/masseffect_nx/assets/...` paths passed back into AssetManager are now reduced to APK-relative names before file access.
- **Audio:** provides the donor's AudioTrack constructor and write overloads, with a bounded PCM16 ring and 44.1-to-48 kHz conversion feeding android32 audout. Calls the donor's AudioCore initializer before NativeOnCreate.
- **Graphics:** creates an EGL GLES2 context on the default Switch window and presents frames through the android32 GL layer. A small GLES2 menu pointer overlay is drawn after the game frame.
- **Input:** translates Switch buttons to the Android key codes expected by this Gamepad binary, inverts the left-stick Y axis to match forward/back movement, routes both sticks through the Gamepad generic-motion JNI export, and supports both a D-pad/controller virtual menu pointer and native Switch touchscreen down/move/up events. Face buttons follow Nintendo positions: A confirms, B cancels, X cloaks, Y uses biotics.
- **Lifecycle:** runs NativeOnCreate, NativeOnSurfaceCreated and NativeOnDrawFrame in a Switch applet loop; includes a guarded orientation-completion handshake before the first HID events, releases input and pauses audio on focus loss, and releases AudioCore/audout on exit.

The module load, JNI/EA subsystem startup, EGL initialization, surface callbacks and entry into the applet frame loop have been verified on console. A visible game frame, menu and playable session are still unverified.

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

## Bundled Android system fonts

The launcher build packages the following Android font files from [jenskutilek/free-fonts](https://github.com/jenskutilek/free-fonts):

- `DroidSans.ttf` — Droid Sans Regular (190,044 bytes).
- `DroidSans-Bold.ttf` — Droid Sans Bold (191,032 bytes).
- `DroidSansFallback.ttf` — Droid Sans Fallback (3,081,908 bytes).

The font files are copied byte-for-byte from the upstream repository. The launcher NRO carries them in its ROMFS; first-run setup installs them under `assets/system_fonts/` and installs the Apache 2.0 license and attribution under `licenses/DroidSans/`. The fallback TTF is stored in the source tree as fixed-size Base64 parts and assembled by `launcher/romfs_extras.sh` during the launcher build. The generated ROMFS entry is the ordinary binary TTF.

These files are port-owned resources, not part of the user's APK or `assets.zip`, and are not removed when the published game-data directory is refreshed.

## Donor audit notes

The user's local donor audit identified an ARM32 ELF and a matching critical-region fingerprint against the native-ARM reference. The full-file SHA-256 differs from that reference, so the port deliberately does not enable raw offset patches solely from the whole-file identity. The 43-region critical fingerprint matches, but this does not prove every offset assumption or every runtime dependency.

The supplied audit also found the expected external archive layout (1,180 published files) and confirmed the two sentinel resources used by the setup validator. The APK manifest was not parsed by that local audit; the shared runtime reads the manifest at launch and checks its package name.

## Current crash analysis and verification gaps

The earlier crash at donor offset `0x5F81E4` inside FreeType's `FT_Request_Size` was traced to the missing Android system font `/system/fonts/DroidSans.ttf`. The current implementation now supplies the matching Droid Sans family instead of using the game's Eurostile face as a system-font substitute.

The latest hardware dump still reports a separate Data Abort at donor offset `0x83110C`, inside `EA::Text::Typesetter::UpdateFontSelection()`. The call through the typesetter's font interface returns `NULL`, and the next instruction dereferences that pointer. The new font bridge is designed to address missing files and directory enumeration, but a successful file open does not by itself prove that EAText registers the font face. The actual `FontServer::GetFont()` result must be checked on hardware.

The original `TextStyles_android.css` is now left untouched. No `TextStyles_switch.css` sidecar or Droid Sans-to-Eurostile family rewrite is generated. The system-font directory is mapped to the separately installed `assets/system_fonts/` directory, with a one-to-one filename mapping.

The five `bad method ID 0x0` warnings in the latest log remain unresolved. The supplied APK DEX does contain `com/ea/blast/MainActivity`; the exact JNI class/method associated with the warnings has not been established.

1. Build the new launcher and confirm its NRO ROMFS contains the three TTFs plus the Apache license and attribution.
2. Launch the updated port and confirm setup installs the three expected files under `assets/system_fonts/` with the expected sizes and CRCs.
3. Confirm `/system/fonts/` opens as a directory, and that `DroidSans.ttf`, `DroidSans-Bold.ttf` and `DroidSansFallback.ttf` open to their matching files.
4. Determine whether `FontServer::GetFont()` now returns a valid face in `Typesetter::UpdateFontSelection()`.
5. Confirm the first non-black rendered game frame and main menu; then verify published resources, audio, controls, gameplay and save/load.

## Reference projects and licensing

- [android32](https://github.com/aks796/android32) — shared runtime
- [Dead Space NX](https://github.com/hazevauks/deadspace_nx) — structural port reference
- [Mass Effect Vita](https://github.com/v-atamanenko/masseffect-vita) — game-specific behavior reference
- [Mass Effect native ARM](https://github.com/EapRules/masseffect-native-arm) — behavior and diagnostics reference

The Linux native-ARM repository is GPL-3.0; its implementation code is not copied into this project. Reference-derived behavior is independently implemented. The project is not affiliated with or endorsed by Electronic Arts.
