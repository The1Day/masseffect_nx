/*
 * Temporary empty table so the adapter shell has the android32 import-table
 * symbol. Replace this file with the generated output after inspecting the
 * actual donor library:
 *
 *   python3 runtime/tools/gen_imports.py --libs /path/to/extracted/lib/armeabi
 *   python3 runtime/tools/gen_imports.py
 *
 * Do not ship this empty table as a playable build.
 */
#include "imports.h"

DynLibFunction dcr_imports[] = {
    {"", 0},
};
int dcr_imports_count = 0;
