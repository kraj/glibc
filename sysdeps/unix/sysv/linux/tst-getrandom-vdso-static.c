/* Check that getrandom uses the vDSO in static programs (BZ 35148).
   Copyright (C) 2026-2027 Free Software Foundation, Inc.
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

#include <ldsodefs.h>
#include <pthreadP.h>
#include <stdint.h>
#include <sys/random.h>
#include <sysdep.h>
#include <sysdep-vdso.h>

#include <support/check.h>
#include <support/xthread.h>

#ifdef HAVE_GETRANDOM_VSYSCALL
static void *
check_getrandom (void *closure)
{
  char buf[16];
  TEST_COMPARE (getrandom (buf, sizeof (buf), 0), sizeof (buf));
  /* The per-thread opaque state is only allocated to call the vDSO.  */
  TEST_VERIFY (THREAD_SELF->getrandom_buf != NULL);
  return NULL;
}
#endif

static int
do_test (void)
{
#ifdef HAVE_GETRANDOM_VSYSCALL
  if (GLRO (dl_vdso_getrandom) == NULL)
    FAIL_UNSUPPORTED ("the vDSO does not provide getrandom");

  /* Same size as struct vgetrandom_opaque_params from linux/random.h.  */
  uint32_t params[16];
  long int ret = INTERNAL_VSYSCALL_CALL (GLRO (dl_vdso_getrandom), 5, NULL, 0,
					 0, params, ~0UL);
  if (ret != 0)
    FAIL_UNSUPPORTED ("the vDSO getrandom is not usable: %ld", ret);

  check_getrandom (NULL);
  xpthread_join (xpthread_create (NULL, check_getrandom, NULL));

  return 0;
#else
  FAIL_UNSUPPORTED ("no getrandom vDSO support");
#endif
}

#include <support/test-driver.c>
