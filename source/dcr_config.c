/*
 * Minimal Mass Effect port settings on the android32 INI engine.
 *
 * Keep this deliberately small until game-specific controls and diagnostics
 * are implemented. The runtime reads its own options from this table.
 */
#include <stddef.h>

#include "rt_cfg.h"

static const CfgOpt k_options[] = {
    CFG_ROW_RESOLUTION("auto", CFG_HELP_RESOLUTION),
    CFG_ROW_BOOST(CFG_HELP_BOOST, NULL),
    CFG_ROW_GL_SELFTEST(NULL),
    CFG_ROW_BOOT_LOG(CFG_HELP_BOOT_LOG, NULL),
    CFG_ROW_LOG_JNI(CFG_HELP_LOG_JNI, NULL),
};

static const CfgTable k_table = {
    .opts = k_options,
    .nopts = CFG_COUNT(k_options),
    .version = 1,
};

void dcr_config_load(void) {
    rt_config_load(&k_table);
}
