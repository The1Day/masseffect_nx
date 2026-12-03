/*
 * Mass Effect: Infiltrator Gamepad adapter for the pinned android32 runtime.
 *
 * port_load stages and relocates the donor ARM32 library. port_run initializes
 * the JNI/EA services and AudioCore, creates the GLES2 window, invokes the
 * game's lifecycle exports and drives NativeOnDrawFrame from the Switch loop.
 *
 * CI verifies compilation/linking only. Donor load, first frame, audio, input
 * and gameplay still require tests on physical Switch hardware.
 */
#include <stdint.h>
#include <stdio.h>
#include <switch.h>

#include "dcr_setup.h"
#include "error.h"
#include "imports.h"
#include "jni.h"
#include "me_game_startup.h"
#include "me_audio.h"
#include "me_renderer.h"
#include "me_input.h"
#include "rt_applet.h"
#include "gl_layer.h"
#include "rt_audout.h"
#include "rt_boot.h"
#include "rt_settings.h"
#include "so_util.h"

void me_compat_init(void);
void me_extract_eamcore(RtSetupCtx *ctx);
void me_extract_published(RtSetupCtx *ctx);

static const char *const k_game_libs[] = {
    "libMassEffect.so",
};

static const RtSetupStep k_setup_steps[] = {
    {"Mass Effect core data", RT_STEP_WITH_ZIP, 700, 740, me_extract_eamcore},
    {"Mass Effect published data", RT_STEP_AFTER_ZIP, 740, 1000, me_extract_published},
};

static so_module g_game;
static int g_game_staged;
static int g_game_sealed;

const RtSetupPlan port_setup_plan = {
    .libs = k_game_libs,
    .nlibs = 1,
    .libs_what = "Unpacking the Mass Effect native library",
    .apk_requirement =
        "This port requires the Mass Effect: Infiltrator Gamepad APK "
        "(com.ea.games.meinfiltrator_gamepad, ARM32 armeabi).",
    .libs_p0 = 500,
    .libs_p1 = 650,
    .classes_p0 = 650,
    .classes_p1 = 700,
    .steps = k_setup_steps,
    .nsteps = sizeof(k_setup_steps) / sizeof(k_setup_steps[0]),
};

int port_load(const char *apk) {
    char lib_path[512];

    /* The shared runtime extracts libMassEffect.so and writes classes.txt. */
    dcr_setup_from_apk(apk);
    me_compat_init();
    rt_root_path(lib_path, sizeof lib_path, "libMassEffect.so");

    debugPrintf("[me] loading donor module: %s\n", lib_path);
    int rc = so_load(&g_game, lib_path, NULL, PORT_SO_REGION_BYTES);
    if (rc != 0)
        fatal_error("so_load(libMassEffect.so) failed: %d", rc);

    debugPrintf("[me] ELF loaded: %d symbols, image %lu KB at %p\n",
                g_game.num_syms, (unsigned long)(g_game.load_size >> 10),
                g_game.load_virtbase);

    rc = so_relocate(&g_game);
    if (rc != 0)
        fatal_error("so_relocate(libMassEffect.so) failed: %d", rc);

    int helpers = so_fix_kuser_helpers(&g_game);
    if (helpers < 0)
        fatal_error("so_fix_kuser_helpers called after sealing the module");

    /* The runtime's generated dcr_imports table and GL resolver serve imports. */
    int missing = so_resolve(&g_game, NULL, 0, 0);
    if (missing != 0)
        fatal_error("libMassEffect.so still has %d unresolved imports. "
                    "Check the GL resolver and donor import audit.", missing);

    g_game_staged = 1;
    debugPrintf("[me] relocations and imports complete; module remains staged\n");
    return 0;
}

static void me_start_native_module(void) {
    if (!g_game_staged || g_game_sealed)
        fatal_error("Mass Effect module is not in the staged state");

    /* Create the generic JNIEnv/JavaVM before any game constructor runs. */
    jni_init();

    so_finalize(&g_game);
    so_flush_caches(&g_game);
    g_game_sealed = 1;
    debugPrintf("[me] module sealed: executable text and writable data mapped\n");

    /* Constructors may call JNI. The generic VM is therefore already ready. */
    so_execute_init_array(&g_game);
    debugPrintf("[me] ELF constructors completed\n");

    uintptr_t entry = so_try_find_addr_rx(&g_game, "JNI_OnLoad");
    if (!entry)
        fatal_error("libMassEffect.so does not export JNI_OnLoad");

    typedef jint (*JniOnLoadFn)(void *vm, void *reserved);
    JniOnLoadFn on_load = (JniOnLoadFn)entry;
    jint version = on_load(g_jni_vm, NULL);
    debugPrintf("[me] JNI_OnLoad returned 0x%08x\n", (unsigned)version);

    /* The donor requests JNI 1.6. Do not proceed into game callbacks until
     * JNI_OnLoad has accepted the runtime's JavaVM. */
    switch ((unsigned)version) {
    case 0x00010002: /* JNI 1.2 */
    case 0x00010004: /* JNI 1.4 */
    case JNI_VERSION_1_6:
        break;
    default:
        fatal_error("JNI_OnLoad returned unsupported version 0x%08x",
                    (unsigned)version);
    }

    /* Keep the ELF metadata until all constructors and JNI_OnLoad have run. */
    so_free_temp(&g_game);
}

void port_run(void) {
    me_start_native_module();
    me_game_startup(&g_game);
    me_audio_core_start(&g_game);
    me_renderer_init();

    uintptr_t create_addr = so_try_find_addr_rx(
        &g_game, "Java_com_ea_blast_MainActivity_NativeOnCreate");
    uintptr_t surface_addr = so_try_find_addr_rx(
        &g_game, "Java_com_ea_blast_AndroidRenderer_NativeOnSurfaceCreated");
    uintptr_t draw_addr = so_try_find_addr_rx(
        &g_game, "Java_com_ea_blast_AndroidRenderer_NativeOnDrawFrame");
    if (!create_addr || !surface_addr || !draw_addr)
        fatal_error("Mass Effect donor is missing an activity/renderer callback");

    typedef void (*GameVoidFn)(void);
    GameVoidFn native_on_create = (GameVoidFn)create_addr;
    GameVoidFn native_on_surface_created = (GameVoidFn)surface_addr;
    GameVoidFn native_on_draw_frame = (GameVoidFn)draw_addr;

    debugPrintf("[me] calling NativeOnCreate\n");
    native_on_create();
    debugPrintf("[me] NativeOnCreate returned\n");
    debugPrintf("[me] calling NativeOnSurfaceCreated\n");
    native_on_surface_created();
    debugPrintf("[me] NativeOnSurfaceCreated returned\n");

    me_input_init(&g_game);
    debugPrintf("[me] entering Switch frame loop\n");
    while (appletMainLoop() && !rt_exit_requested()) {
        rt_applet_poll();
        if (rt_exit_requested())
            break;
        if (!rt_focused()) {
            svcSleepThread(50000000ll);
            continue;
        }
        /* Match the donor's loop: the engine advances first, then HID
         * callbacks are dispatched against the initialized game singleton. */
        native_on_draw_frame();
        me_input_poll();
        float cursor_x = 0.0f, cursor_y = 0.0f;
        if (me_input_cursor_position(&cursor_x, &cursor_y))
            me_renderer_draw_cursor(cursor_x, cursor_y);
        me_renderer_swap();
    }
    debugPrintf("[me] frame loop ended (%u EGL frame(s))\n",
                (unsigned)dcr_gl_frames());
    rt_applet_stop();
    me_renderer_close();
}

void port_focus_lost(void) {
    debugPrintf("[me] focus lost: releasing input and pausing audout\n");
    me_input_reset();
    rt_audout_pause(1);
}

void port_focus_gained(void) {
    debugPrintf("[me] focus regained: resuming audout\n");
    rt_audout_pause(0);
}

const char *port_apk_help(void) {
    return "Place your own Mass Effect: Infiltrator Gamepad APK in "
           "/switch/masseffect_nx/. Also copy the user-supplied assets.zip "
           "containing Android/data/com.ea.games.meinfiltrator_gamepad/published/ "
           "into the same folder. The port extracts it into assets/published/.";
}
