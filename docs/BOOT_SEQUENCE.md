# Mass Effect: Infiltrator boot sequence

This document separates observed source behavior from the initial Switch implementation decision. The sequence is for the Android Gamepad v1.0.58 build and must be revalidated against the exact uploaded donor library.

## 1. Shared preconditions

Before running any game code:
1. Start the android32 runtime and its JavaVM/JNIEnv compatibility environment.
2. Locate and validate the user's APK.
3. Extract `lib/armeabi/libMassEffect.so` into the game folder using the runtime setup plan.
4. Ensure the separately supplied game data is mounted at the expected root, including `assets/EAMCore.ini` and `assets/published/`.
5. Load and relocate the library through android32 `so_util`.
6. Resolve imports against the generated runtime/port import table. Do not run constructors with unresolved strong imports.
7. Prepare the Mass Effect-specific JNI object/class handlers.

The exact placement of VM initialization and ELF constructors must follow the pinned runtime's actual API and the game's constructor behavior. The game adapter must not create a second VM.

## 2. Required game entry points

The Linux Mass Effect reference identifies these required exports:
- `JNI_OnLoad`
- `Java_com_ea_blast_MainActivity_NativeOnCreate`
- `Java_com_ea_blast_AndroidRenderer_NativeOnSurfaceCreated`
- `Java_com_ea_blast_AndroidRenderer_NativeOnDrawFrame`

Also observed:
- `Java_com_ea_easp_EASPHandler_initJNI`
- `Java_com_ea_EAThread_EAThread_Init`
- `Java_com_ea_EAIO_EAIO_StartupNativeImpl`
- `Java_com_ea_EAMIO_StorageDirectory_StartupNativeImpl`
- `Java_com_ea_EAAudioCore_AndroidEAAudioCore_Init`
- Gamepad input: `Java_com_ea_games_meinfiltrator_1gamepad_MassEffectActivity_NativeDispatchGenericMotionEvent`

Validate presence and signatures from the actual `libMassEffect.so` before binding.

## 3. EA startup order shared by the references

Both Mass Effect sources call the following EA initialization functions after `JNI_OnLoad` and before `NativeOnCreate`:

1. `Java_com_ea_easp_EASPHandler_initJNI` — requires a valid EASPHandler object in the Linux reference.
2. `Java_com_ea_EAThread_EAThread_Init`.
3. `Java_com_ea_EAIO_EAIO_StartupNativeImpl` — receives an AssetManager and data/external-storage paths.
4. `Java_com_ea_EAMIO_StorageDirectory_StartupNativeImpl`.

EAIO is not optional: the Linux reference documents a null-VM failure on the first resource open when its startup is omitted. The Mass Effect adapter must provide real, valid object instances where the target code dereferences or stores them; sentinel jobject values are not a safe general substitute.

## 4. AudioCore ordering differs between the references

The Vita source's `loader/main.c` calls `NativeOnCreate` and then invokes its `EAAudioCore__Startup()` helper.

The inspected Linux ARM source's `src/main.cpp` deliberately initializes `AndroidEAAudioCore_Init` before `NativeOnCreate`. Its comment explains that the engine opens `published/sounds/soundBase.sb` during content initialization and dereferences the AudioCore object, so skipping or delaying AudioCore causes an invalid object fault.

**Initial Switch hypothesis:** implement the Linux reference's order (AudioCore initialization before `NativeOnCreate`) because that source documents a concrete observed failure and a later working startup. Keep it isolated so the order can be changed if logs on the target donor contradict it.

The Linux reference constructs an Android `AudioTrack` compatibility object and initializes AudioCore for stereo PCM16 at 44.1 kHz. android32's Switch output queue is 48 kHz; the adapter must handle this mismatch rather than passing an incorrect sample rate or copying Vita audio calls.

## 5. Initial Switch lifecycle proposal

After the preconditions and EA startup above:

1. Initialize the AudioTrack/AudioCore adapter.
2. Call `Java_com_ea_blast_MainActivity_NativeOnCreate`.
3. Call `Java_com_ea_blast_AndroidRenderer_NativeOnSurfaceCreated`.
4. Call the optional keyboard visibility callback only if the donor requires it and the JNI receiver/signature are valid.
5. Initialize the Switch input translation layer.
6. Run the port-owned frame loop:
   - poll Switch HID;
   - emit gamepad generic-motion, key and pointer callbacks as needed;
   - call `Java_com_ea_blast_AndroidRenderer_NativeOnDrawFrame`;
   - present/swap using the android32 EGL/GL path;
   - process suspend/resume and orientation/lifecycle state.

Do not call `NativeOnSurfaceChanged` merely because an Android sample usually does. The inspected Linux reference says this donor's renderer is initialized through `NativeOnSurfaceCreated` and does not call `NativeOnSurfaceChanged`. Verify the actual export/use before finalizing.

## 6. Frame loop and input

The gamepad build needs more than key events. The Linux reference identifies:
- keyboard JNI down/up callbacks;
- `TouchSurfaceAndroid_NativeOnPointerEvent`;
- accelerometer callback;
- gamepad-specific `MassEffectActivity_NativeDispatchGenericMotionEvent`.

The original UI is touch-oriented. A Switch adapter is expected to provide a visible cursor for menus and virtual touch gestures for movement/aiming, while mapping the physical controller to the dedicated gamepad generic-motion callback where supported. Exact axis order, action codes, JNI receiver and softfp argument ABI must be confirmed from the donor export and reference source before implementation.

## 7. Sequence validation checklist

- [ ] Actual donor contains all required exports.
- [ ] VM/JNI are ready before constructors and JNI_OnLoad.
- [ ] EASP handler object is valid.
- [ ] EAThread initialization succeeds.
- [ ] EAIO receives a valid AssetManager and correct paths.
- [ ] EAMIO storage initialization succeeds.
- [ ] AudioCore is initialized at the selected point and soundBase loads.
- [ ] NativeOnCreate returns.
- [ ] NativeOnSurfaceCreated returns and creates the first render state.
- [ ] First NativeOnDrawFrame returns.
- [ ] Frame presentation works on Switch.
- [ ] Controller reaches menus and gameplay.
