/*
 * me_compat.c -- Mass Effect-specific compatibility edges not supplied by
 * the pinned android32 runtime.
 *
 * Keep this file limited to the exact donor's remaining imports. The generic
 * JNI, loader, Bionic, pthread, stdio and graphics implementations remain in
 * android32.
 */
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <switch.h>

#include "bionic.h"
#include "dcr_path.h"
#include "error.h"

#include <sys/stat.h>

/* ---------------------------------------------------------------- atomics
 * Signatures and return values match Android bionic's legacy sys/atomics.h:
 * cmpxchg returns 0 on success / 1 on mismatch; dec/inc return the old value;
 * swap returns the value replaced. Sequential consistency is conservative
 * and preserves the ordering of these legacy synchronization primitives.
 */
int b___atomic_cmpxchg(int old_value, int new_value, volatile int *ptr) {
  return __atomic_compare_exchange_n(ptr, &old_value, new_value, 0,
                                     __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST) ? 0 : 1;
}

int b___atomic_dec(volatile int *ptr) {
  return __atomic_fetch_sub(ptr, 1, __ATOMIC_SEQ_CST);
}

int b___atomic_inc(volatile int *ptr) {
  return __atomic_fetch_add(ptr, 1, __ATOMIC_SEQ_CST);
}

int b___atomic_swap(int new_value, volatile int *ptr) {
  return __atomic_exchange_n(ptr, new_value, __ATOMIC_SEQ_CST);
}

/* ---------------------------------------------------------------- libm */
int b___isinf(double value) {
  return __builtin_isinf(value) ? 1 : 0;
}

/* --------------------------------------------------------------- stdio */
int b_fwide(void *fp, int mode) {
  /* Game-owned FILEs returned by b_fopen are newlib FILE objects. Bionic's
   * three standard-stream sentinels are converted to their host counterparts
   * just as bionic_stdio.c does for its other FILE operations. */
  if (fp == &b___sF[0])
    return fwide(stdin, mode);
  if (fp == &b___sF[B_FILE_SIZE])
    return fwide(stdout, mode);
  if (fp == &b___sF[2 * B_FILE_SIZE])
    return fwide(stderr, mode);
  return fwide((FILE *)fp, mode);
}

/* ------------------------------------------------------------- pthreads */
int b_pthread_attr_setstack(b_pthread_attr_t *attr, void *stackaddr, size_t stacksize) {
  if (!attr || !stackaddr || stacksize < 0x4000)
    return L_EINVAL;

  /* android32's libnx pthread_create path allocates and owns the actual stack;
   * its current API does not accept caller-owned stack memory. Do not report
   * success for an operation that cannot be honoured. The caller can still
   * request a stack size with pthread_attr_setstacksize(). */
  (void)stackaddr;
  (void)stacksize;
  return L_ENOSYS;
}

int b_pthread_mutexattr_setpshared(b_pthread_mutexattr_t *attr, int pshared) {
  if (!attr || (pshared != 0 && pshared != 1))
    return L_EINVAL;

  /* All game threads live in one Horizon process. A process-shared mutex has
   * no other process to share with, so both valid values use the runtime's
   * same in-process mutex implementation. */
  return 0;
}

/* -------------------------------------------------------------- timezone
 * Bionic exports these data symbols from libc. Set them from Horizon's user
 * time zone after android32's dcr_time_init() has run and before JNI/game init.
 */
static char g_me_tz_standard[16] = "UTC";
static char g_me_tz_daylight[16] = "UTC";

long b_timezone = 0; /* seconds west of UTC */
char *b_tzname[2] = {g_me_tz_standard, g_me_tz_daylight};

/* The Gamepad build asks EA's string system for ENG_US regardless of the
 * Switch language. Select the best available translation here; port_path_fixup()
 * maps the one known string-table path to this directory. No game data is
 * copied or modified on disk.
 */
typedef struct MeLocaleChoice {
  const char *switch_code;
  const char *language;
  const char *locale;
  const char *strings_directory;
} MeLocaleChoice;

static const MeLocaleChoice k_me_english_locale = {
  "en-US", "en", "en_US", "ENG_US"
};

/* The Gamepad package contains one translation set for each of these
 * languages. Region variants share the package's available translation. */
static const MeLocaleChoice k_me_locale_choices[] = {
  {"ja",       "ja", "ja_JP", "JPN_JP"},
  {"en-US",    "en", "en_US", "ENG_US"},
  {"en-GB",    "en", "en_US", "ENG_US"},
  {"fr",       "fr", "fr_FR", "FRE_FR"},
  {"fr-CA",    "fr", "fr_FR", "FRE_FR"},
  {"de",       "de", "de_DE", "GER_DE"},
  {"it",       "it", "it_IT", "ITA_IT"},
  {"es",       "es", "es_ES", "SPA_ES"},
  {"es-419",   "es", "es_ES", "SPA_ES"},
  {"zh-CN",    "zh", "zh_CN", "CHS_CN"},
  {"zh-Hans",  "zh", "zh_CN", "CHS_CN"},
  {"ko",       "ko", "ko_KR", "KOR_KR"},
  {"ru",       "ru", "ru_RU", "RUS_RU"},
};

static char g_me_switch_language[9] = "en-US";
static char g_me_game_language[3] = "en";
static char g_me_game_locale[16] = "en_US";
static char g_me_strings_directory[8] = "ENG_US";

static const MeLocaleChoice *me_find_locale_choice(const char *language) {
  for (size_t i = 0;
       i < sizeof(k_me_locale_choices) / sizeof(k_me_locale_choices[0]);
       i++) {
    if (!strcmp(language, k_me_locale_choices[i].switch_code))
      return &k_me_locale_choices[i];
  }
  return NULL;
}

static int me_strings_directory_available(const char *directory) {
  char path[512];
  int n = snprintf(path, sizeof(path),
                   "%s/assets/published/strings/%s/masseffect.bin",
                   dcr_game_root(), directory);
  if (n <= 0 || (size_t)n >= sizeof(path))
    return 0;

  struct stat st;
  return stat(path, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0;
}

static void me_select_system_locale(void) {
  u64 language_code = 0;
  Result rc = setInitialize();
  if (R_FAILED(rc)) {
    debugPrintf("[me/locale] settings service unavailable; using English\n");
    return;
  }

  rc = setGetSystemLanguage(&language_code);
  setExit();
  if (R_FAILED(rc)) {
    debugPrintf("[me/locale] could not read Switch language; using English\n");
    return;
  }

  char switch_language[sizeof(language_code) + 1];
  memcpy(switch_language, &language_code, sizeof(language_code));
  switch_language[sizeof(language_code)] = '\0';
  if (!switch_language[0]) {
    debugPrintf("[me/locale] Switch returned an empty language; using English\n");
    return;
  }

  snprintf(g_me_switch_language, sizeof(g_me_switch_language), "%s",
           switch_language);

  const MeLocaleChoice *choice = me_find_locale_choice(switch_language);
  if (!choice) {
    debugPrintf("[me/locale] no Gamepad translation for %s; using English\n",
                switch_language);
    choice = &k_me_english_locale;
  }

  if (!me_strings_directory_available(choice->strings_directory)) {
    debugPrintf("[me/locale] strings/%s/masseffect.bin unavailable; using English\n",
                choice->strings_directory);
    choice = &k_me_english_locale;
  }

  snprintf(g_me_game_language, sizeof(g_me_game_language), "%s",
           choice->language);
  snprintf(g_me_game_locale, sizeof(g_me_game_locale), "%s",
           choice->locale);
  snprintf(g_me_strings_directory, sizeof(g_me_strings_directory), "%s",
           choice->strings_directory);

  debugPrintf("[me/locale] Switch=%s; game language=%s locale=%s; available strings=%s\n",
              g_me_switch_language, g_me_game_language, g_me_game_locale,
              g_me_strings_directory);
}

const char *me_game_language(void) {
  return g_me_game_language;
}

const char *me_game_locale(void) {
  return g_me_game_locale;
}

const char *me_game_strings_directory(void) {
  return g_me_strings_directory;
}

void me_compat_init(void) {
  me_select_system_locale();
  uint64_t now_utc = 0;
  TimeCalendarTime calendar;
  TimeCalendarAdditionalInfo additional;

  b_timezone = 0;
  snprintf(g_me_tz_standard, sizeof(g_me_tz_standard), "UTC");
  snprintf(g_me_tz_daylight, sizeof(g_me_tz_daylight), "UTC");
  b_tzname[0] = g_me_tz_standard;
  b_tzname[1] = g_me_tz_daylight;

  if (R_FAILED(timeGetCurrentTime(TimeType_UserSystemClock, &now_utc)))
    return;
  if (R_FAILED(timeToCalendarTimeWithMyRule(now_utc, &calendar, &additional)))
    return;

  /* Bionic's timezone is seconds WEST of UTC; Horizon reports offset EAST. */
  b_timezone = -(long)additional.offset;
  size_t n = sizeof(additional.timezoneName);
  if (n >= sizeof(g_me_tz_standard))
    n = sizeof(g_me_tz_standard) - 1;
  memcpy(g_me_tz_standard, additional.timezoneName, n);
  g_me_tz_standard[n] = '\0';
  memcpy(g_me_tz_daylight, g_me_tz_standard, n + 1);
}
