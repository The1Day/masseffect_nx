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

void me_compat_init(void) {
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
