# Mass Effect: Infiltrator — Nintendo Switch port

Independent homebrew porting project targeting **Mass Effect: Infiltrator, Android Gamepad edition (ARM32 / armeabi)** on Nintendo Switch.

The port reuses the shared **android32** runtime for Horizon OS. This repository contains the game-specific loader adapter, JNI/EA startup, external asset handling, AudioTrack bridge, GLES2 renderer, Switch controller input and frame loop.

> **Current status:** the port loads its ARM32 module, completes JNI/EA startup, creates the EGL surface and enters the frame loop on Switch. The latest hardware run confirms the generated EASP stylesheet is being served, the EASP config and both EASP packages open, and system-font file requests are redirected to the shipped Eurostile TTF. However, the crash remains at `EA::Text::Typesetter::UpdateFontSelection()` with `FontServer::GetFont()` returning `NULL`. The same log shows six requests for the directory `/system/fonts/`; the previous path fix incorrectly redirected that directory to a regular TTF file, causing font enumeration to fail. `main` now maps the directory to the game's `published/fonts/` directory while continuing to map individual Android font files to Eurostile, and logs successful low-level font opens. This latest directory fix is committed but not yet built or retested. Five `bad method ID 0x0` warnings remain a separate unresolved issue. The main menu, gameplay and save/load are **not yet verified**.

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

Run #130 includes the generated EASP stylesheet with Droid Sans family selectors mapped to Eurostile and system-font redirect diagnostics. The corresponding hardware run confirmed the sidecar was used but still crashed in `FontServer::GetFont()`. This build predates the directory-versus-file path fix now on `main`.

## Bring-up implemented so far

- **Native module:** stages the ARM32 library with android32 `so_util`, relocates it, resolves the import table, finalizes the image, runs constructors and calls `JNI_OnLoad`.
- **EA/JNI startup:** initializes EASP, EAThread, EAIO and EAMIO through the donor exports. The setup stage augments dex-derived `classes.txt` with port-owned Java shim classes that are absent from the APK. Implements `com/ea/games/Util.getPackage()`, `getContentPath()` and `getTotalMemory()`, plus the separate EASP virtual-keyboard delegate contract. The APK DEX already contains `com/ea/blast/MainActivity`; the five `bad method ID 0x0` warnings seen on hardware are still under investigation and are not currently attributed to that class. All three EAMIO directory getters share a tested writable directory.
- **Assets:** extracts `assets/EAMCore.ini` and the complete APK `assets/` tree, plus the package-specific `published/` tree from a user-provided external ZIP. The JNI asset bridge provides open, openFd, read, skip, close, list and AssetFileDescriptor length operations. Android `/system/fonts/*` requests are redirected to the title's own `EurostileLTStd.ttf`; setup validates the fallback. EASP's two incorrect `resource_Android.cfg` lookup paths are mapped to the actual APK location. Absolute `sdmc:/switch/masseffect_nx/assets/...` paths passed back into AssetManager are now reduced to APK-relative names before file access.
- **Audio:** provides the donor's AudioTrack constructor and write overloads, with a bounded PCM16 ring and 44.1-to-48 kHz conversion feeding android32 audout. Calls the donor's AudioCore initializer before NativeOnCreate.
- **Graphics:** creates an EGL GLES2 context on the default Switch window and presents frames through the android32 GL layer. A small GLES2 menu pointer overlay is drawn after the game frame.
- **Input:** translates Switch buttons to the Android key codes expected by this Gamepad binary, routes both sticks through its generic-motion JNI export and uses touchscreen pointer events for the d-pad menu cursor.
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

## Donor audit notes

The user's local donor audit identified an ARM32 ELF and a matching critical-region fingerprint against the native-ARM reference. The full-file SHA-256 differs from that reference, so the port deliberately does not enable raw offset patches solely from the whole-file identity. The 43-region critical fingerprint matches, but this does not prove every offset assumption or every runtime dependency.

The supplied audit also found the expected external archive layout (1,180 published files) and confirmed the two sentinel resources used by the setup validator. The APK manifest was not parsed by that local audit; the shared runtime reads the manifest at launch and checks its package name.

## Current crash analysis and verification gaps

The previous crash at donor offset `0x5F81E4` inside FreeType's `FT_Request_Size` was traced to the absent Android system font `/system/fonts/DroidSans.ttf`. `main` redirects all `/system/fonts/*` requests to the shipped `assets/published/fonts/EurostileLTStd.ttf`; the setup stage validates that file's presence and expected size.

The latest Atmosphère dump is a separate Data Abort at donor offset `0x83110C`, inside `EA::Text::Typesetter::UpdateFontSelection()`. Disassembly shows the typesetter calls the `EA::Text::FontServer::GetFont(...)` virtual method; it returns `NULL`, and the next instruction dereferences that pointer. This does **not** prove a glyph-cache failure. The leading investigation is now whether EASP resource setup and EAText style/font-face registration complete correctly.

The latest `debug(7).log` also showed that `com/ea/games/Util.getPackage()` was unimplemented, the EASP-specific virtual keyboard class and `SetCursor(II)V` were missing, and EASP looked for `resource_Android.cfg` under `WinSet/Package/` although the APK stores it at `EASP/WinSet/resource_Android.cfg`. `main` now implements the Util methods, the EASP keyboard delegate methods, and redirects both incorrect config lookup variants to the actual APK asset. These changes compile in CI but are not yet verified on hardware.

1. Retest on Switch and confirm `Util.getPackage`, `Util.getContentPath` and `Util.getTotalMemory` callbacks appear in the log.
2. Confirm EASP opens `resource_Android.cfg` and both `Package/Android/EASP.package` resources without missing-file messages.
3. Determine why `FontServer::GetFont()` returns `NULL`; verify the style sheet and font-face registration path.
4. Confirm the first non-black rendered game frame and main menu.
5. Confirm published resources, AudioCore playback, controller input, gameplay and save/load.

## Reference projects and licensing

- [android32](https://github.com/aks796/android32) — shared runtime
- [Dead Space NX](https://github.com/hazevauks/deadspace_nx) — structural port reference
- [Mass Effect Vita](https://github.com/v-atamanenko/masseffect-vita) — game-specific behavior reference
- [Mass Effect native ARM](https://github.com/EapRules/masseffect-native-arm) — behavior and diagnostics reference

The Linux native-ARM repository is GPL-3.0; its implementation code is not copied into this project. Reference-derived behavior is independently implemented. The project is not affiliated with or endorsed by Electronic Arts.
