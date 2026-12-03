/*
 * me_jni.c -- initial handler registry for the generic android32 JNI core.
 *
 * JNI_OnLoad installs the donor library's native registrations through the
 * runtime's RegisterNatives implementation. Java-side methods and fields
 * required by later EA/game startup stages will be added after the first
 * JNI_OnLoad trace identifies the actual calls the engine makes.
 */
#include <stddef.h>

#include "jni.h"

const JMethodDef jni_method_defs[] = {
    {NULL, NULL, NULL, NULL},
};

const JFieldDef jni_field_defs[] = {
    {NULL, NULL, NULL, 0, NULL},
};

const char *const jni_class_supers[][2] = {
    {NULL, NULL},
};

const char *const jni_missing_classes[] = {
    NULL,
};
