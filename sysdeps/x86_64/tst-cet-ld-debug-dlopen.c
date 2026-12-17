/* Check LD_DEBUG=security output for dlopen of an object without SHSTK.
   Copyright The GNU Toolchain Authors.
   This file is part of the GNU C Library.

   The GNU C Library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 2.1 of the License, or (at your option) any later version.

   The GNU C Library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the GNU C Library; if not, see
   <https://www.gnu.org/licenses/>.  */

/* Under permissive, the dlopen disables SHSTK, or fails if
   TST_MULTI_THREADED starts a second thread; under "on" it keeps SHSTK.
   The helper ignores the exit status except 77, so the Makefile fails
   the test on the "error:" line that a failed check below prints.  */

#include <dlfcn.h>
#include <stddef.h>
#include <string.h>
#include <sys/platform/x86.h>

#include <support/check.h>
#include <support/xthread.h>

#ifdef TST_MULTI_THREADED
static pthread_barrier_t barrier;

static void *
thread_func (void *closure)
{
  /* Wait until started, then until dlopen has returned.  */
  xpthread_barrier_wait (&barrier);
  xpthread_barrier_wait (&barrier);
  return NULL;
}
#endif

static int
do_test (void)
{
  static const char modname[] = "tst-cet-legacy-mod-4.so";

  if (!CPU_FEATURE_ACTIVE (SHSTK))
    FAIL_UNSUPPORTED ("SHSTK is not active");

#ifdef TST_MULTI_THREADED
  xpthread_barrier_init (&barrier, NULL, 2);
  pthread_t thr = xpthread_create (NULL, thread_func, NULL);
  xpthread_barrier_wait (&barrier);
#endif

  void *h = dlopen (modname, RTLD_LAZY);

#ifdef TST_MULTI_THREADED
  xpthread_barrier_wait (&barrier);
  xpthread_join (thr);
  xpthread_barrier_destroy (&barrier);

  if (h != NULL)
    FAIL_EXIT1 ("dlopen of '%s' succeeded with a second thread running",
		modname);
  const char *err = dlerror ();
  if (strstr (err, "rebuild shared object with SHSTK support enabled")
      == NULL)
    FAIL_EXIT1 ("incorrect dlopen '%s' error: %s", modname, err);
#else
  if (h == NULL)
    FAIL_EXIT1 ("cannot dlopen '%s': %s", modname, dlerror ());
  dlclose (h);
#endif

  return 0;
}

#include <support/test-driver.c>
