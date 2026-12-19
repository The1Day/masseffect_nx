/* Mass Effect: Infiltrator Gamepad target configuration for android32. */
#ifndef MASSEFFECT_PORT_CONFIG_H
#define MASSEFFECT_PORT_CONFIG_H

#define PORT_TITLE   "Mass Effect: Infiltrator"
#define PORT_NAME    "meinfiltrator_nx"
/* Preserve user data from the previous SD-card folder name. */
#define PORT_OLD_ROOT_PATHS "/switch/masseffect_nx"
#define PORT_PACKAGE "com.ea.games.meinfiltrator_gamepad"
#define PORT_BANNER  "meinfiltrator_nx: Mass Effect: Infiltrator (Gamepad, ARM32)"
#define PORT_ABI_DIR "lib/armeabi/"

#define PORT_APK_DESC "Mass Effect: Infiltrator v1.0.58 Gamepad"

/* Match by both package and the target ARM library, not by APK filename. */
#define PORT_APK_ROLES                                                                         \
  {.what = "the game", .need = (const char *const[]){"lib/armeabi/libMassEffect.so", NULL},    \
   .package = PORT_PACKAGE}

#define PORT_SETUP_NOTE "Preparing Mass Effect: Infiltrator"

#define RT_PAD_MAX_PLAYERS 1
#define RT_SCREEN_W 640
#define RT_SCREEN_H 480
#define RT_GL_BLIT 0 /* this donor uses GLES2; the menu cursor is a GLES2 overlay */

#endif /* MASSEFFECT_PORT_CONFIG_H */
