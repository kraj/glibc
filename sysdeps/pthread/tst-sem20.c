/* Check that sem_open preserves the thread cancellation state (BZ 35054).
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

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <unistd.h>
#include <support/check.h>
#include <support/support.h>

static void
check_cancelstate (int state)
{
  int old;
  TEST_COMPARE (pthread_setcancelstate (state, &old), 0);
  TEST_COMPARE (old, state);
}

static void
check_sem_open (const char *name, int state)
{
  TEST_COMPARE (pthread_setcancelstate (state, NULL), 0);

  sem_t *s = sem_open (name, O_CREAT | O_EXCL, 0600, 0);
  if (s == SEM_FAILED)
    {
      if (errno == ENOSYS || errno == EACCES)
	FAIL_UNSUPPORTED ("sem_open not supported or not allowed: %m");
      FAIL_EXIT1 ("sem_open: %m");
    }
  check_cancelstate (state);
  TEST_COMPARE (sem_close (s), 0);
  TEST_COMPARE (sem_unlink (name), 0);

  /* The failure paths must restore the cancellation state as well.  */
  TEST_VERIFY (sem_open (name, O_CREAT, 0600, SEM_VALUE_MAX + 1U)
	       == SEM_FAILED);
  check_cancelstate (state);
}

static int
do_test (void)
{
  char *name = xasprintf ("/glibc-tst-sem20-%d", (int) getpid ());

  check_sem_open (name, PTHREAD_CANCEL_DISABLE);
  check_sem_open (name, PTHREAD_CANCEL_ENABLE);

  free (name);
  return 0;
}

#include <support/test-driver.c>
