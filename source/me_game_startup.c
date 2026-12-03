/*
 * me_game_startup.c -- initialize the EA subsystems exported by the donor.
 *
 * This is an adapter around the game's JNI exports. The android32 runtime
 * owns the JavaVM/JNIEnv and the ELF loader; this file must not create either.
 */
#include <stdint.h>
#include <stdio.h>

#include <string.h>

#include "dcr_path.h"
#include "error.h"
#include "jni.h"
#include "me_game_startup.h"

void me_jni_bind_game_module(so_module *module);

/* The donor receives Android/POSIX paths, never Horizon's sdmc: prefix.
 * android32 adds that device prefix back at the filesystem boundary.
 */
static const char *me_engine_path(const char *path) {
    return path && !strncmp(path, "sdmc:", 5) ? path + 5 : path;
}

static uintptr_t me_require_export(so_module *module, const char *name) {
    uintptr_t address = so_try_find_addr_rx(module, name);
    if (!address)
        fatal_error("Mass Effect is missing required export: %s", name);
    return address;
}

void me_game_startup(so_module *module) {
    me_jni_bind_game_module(module);
    if (!module || !g_jni_env || !g_jni_vm)
        fatal_error("Mass Effect EA startup requires an initialized JNI runtime");

    typedef void (*EaspInitFn)(void *env, void *handler);
    typedef void (*EaThreadInitFn)(void *env);
    typedef void (*EaIoInitFn)(void *env, void *reserved, void *asset_manager,
                                void *files_dir, void *external_storage_dir);
    typedef void (*EaMioInitFn)(void *env);

    EaspInitFn easp_init = (EaspInitFn)me_require_export(
        module, "Java_com_ea_easp_EASPHandler_initJNI");
    EaThreadInitFn thread_init = (EaThreadInitFn)me_require_export(
        module, "Java_com_ea_EAThread_EAThread_Init");
    EaIoInitFn eaio_init = (EaIoInitFn)me_require_export(
        module, "Java_com_ea_EAIO_EAIO_StartupNativeImpl");
    EaMioInitFn eamio_init = (EaMioInitFn)me_require_export(
        module, "Java_com_ea_EAMIO_StorageDirectory_StartupNativeImpl");

    /* JNI handlers in me_jni.c make these real, typed Java objects. */
    void *easp_handler = jni_new("com/ea/easp/EASPHandler");
    void *asset_manager = jni_singleton("android/content/res/AssetManager");
    /* Match the native ARM reference: EAIO derives its subdirectories from
     * the game root. Passing pre-appended data/files and external/files makes
     * its own path builder append a second virtual root (seen as saves/sdmc:).
     */
    void *files_dir = jni_str(me_engine_path(dcr_game_root()));
    void *external_dir = jni_str(me_engine_path(dcr_game_root()));

    if (!easp_handler || !asset_manager || !files_dir || !external_dir)
        fatal_error("Could not allocate Mass Effect's startup JNI objects");

    debugPrintf("[me] EA startup: EASPHandler.initJNI\n");
    easp_init(g_jni_env, easp_handler);
    jni_exception_report("EASPHandler.initJNI");

    debugPrintf("[me] EA startup: EAThread.Init\n");
    thread_init(g_jni_env);
    jni_exception_report("EAThread.Init");

    debugPrintf("[me] EA startup: EAIO.StartupNativeImpl\n");
    debugPrintf("[me] EAIO paths (game root): files=%s external=%s\n",
                jni_utf(files_dir), jni_utf(external_dir));
    eaio_init(g_jni_env, NULL, asset_manager, files_dir, external_dir);
    jni_exception_report("EAIO.StartupNativeImpl");

    debugPrintf("[me] EA startup: EAMIO.StorageDirectory.StartupNativeImpl\n");
    eamio_init(g_jni_env);
    jni_exception_report("EAMIO.StorageDirectory.StartupNativeImpl");

    debugPrintf("[me] EA subsystem startup completed; JNI objects=%d\n",
                jni_live_objects());
}
