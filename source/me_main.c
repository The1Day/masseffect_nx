/*
 * Minimal adapter shell for the android32 port contract.
 *
 * This file deliberately does not load libMassEffect.so yet. The loader,
 * import table, JNI class handlers, data bridge, audio and frame loop will be
 * implemented only after donor ELF/assets inspection.
 */
#include "dcr_setup.h"
#include "error.h"
#include "rt_boot.h"

void me_compat_init(void);

static const char *const k_game_libs[] = {
    "libMassEffect.so",
};

const RtSetupPlan port_setup_plan = {
    .libs = k_game_libs,
    .nlibs = 1,
    .libs_what = "Unpacking the Mass Effect native library",
    .apk_requirement =
        "This port requires the Mass Effect: Infiltrator Gamepad v1.0.58 APK "
        "(com.ea.games.meinfiltrator_gamepad, ARM32 armeabi).",
    .libs_p0 = 650,
    .libs_p1 = 850,
    .classes_p0 = 850,
    .classes_p1 = 950,
};

int port_load(const char *apk) {
    /* Generic android32 setup extracts the selected library and classes.txt. */
    dcr_setup_from_apk(apk);
    me_compat_init(); /* Bionic timezone globals, before any EA/JNI startup */
    return 0;
}

void port_run(void) {
    fatal_error("Mass Effect adapter is not implemented yet. See docs/ROADMAP.md.");
}

const char *port_apk_help(void) {
    return "Place your own Mass Effect: Infiltrator Gamepad v1.0.58 APK in "
           "/switch/masseffect_nx/. The required game data must be installed "
           "separately; see docs/ARCHITECTURE.md.";
}
