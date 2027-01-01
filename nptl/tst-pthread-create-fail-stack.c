/* Check that the stack of a failed pthread_create is freed.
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
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <support/check.h>
#include <support/support.h>
#include <support/xstdio.h>
#include <support/xthread.h>

enum
{
  stack_size = 1024 * 1024,
  attempts = 16
};

static void *
noop (void *closure)
{
  return NULL;
}

/* Return the size of the address space of the process, in bytes.  Use
   /proc/self/maps instead of /proc/self/statm, since qemu-user emulates
   only the former for the guest process.  */
static size_t
mapped_size (void)
{
  FILE *f = xfopen ("/proc/self/maps", "r");
  size_t total = 0;
  char *line = NULL;
  size_t len = 0;
  while (xgetline (&line, &len, f) > 0)
    {
      size_t start, end;
      TEST_COMPARE (sscanf (line, "%zx-%zx", &start, &end), 2);
      total += end - start;
    }
  free (line);
  xfclose (f);
  return total;
}

static int
do_test (void)
{
  support_need_proc ("Reads /proc/self/maps.");

  pthread_attr_t attr;
  xpthread_attr_init (&attr);
  xpthread_attr_setstacksize (&attr, stack_size);

  /* Do the allocations of the first thread creation and the first mapped_size
     call before the baseline.  */
  xpthread_join (xpthread_create (&attr, noop, NULL));

  mapped_size ();

  /* Make clone fail with EAGAIN.  The process count of the user is at
     least 2 (this test and the test driver).  */
  struct rlimit orig;
  if (getrlimit (RLIMIT_NPROC, &orig) != 0)
    FAIL_EXIT1 ("getrlimit (RLIMIT_NPROC): %m");
  struct rlimit one = { .rlim_cur = 1, .rlim_max = orig.rlim_max };
  if (setrlimit (RLIMIT_NPROC, &one) != 0)
    FAIL_UNSUPPORTED ("setrlimit (RLIMIT_NPROC): %m");

  size_t before = mapped_size ();
  int ret = 0;
  for (int i = 0; i < attempts; i++)
    {
      pthread_t thr;
      ret = pthread_create (&thr, &attr, noop, NULL);
      if (ret == 0)
	{
	  xpthread_join (thr);
	  break;
	}
    }
  size_t after = mapped_size ();

  if (setrlimit (RLIMIT_NPROC, &orig) != 0)
    FAIL_EXIT1 ("setrlimit (RLIMIT_NPROC): %m");

  if (ret == 0)
    FAIL_UNSUPPORTED ("RLIMIT_NPROC does not limit thread creation"
		      " (privileged process?)");
  TEST_COMPARE (ret, EAGAIN);

  /* The stack cache size is 0, so each failed pthread_create must return its
     stack to the kernel and the size should not change.  The margin of one
     stack allows for unrelated allocations, while a single leaked stack is
     enough to fail the test.  */
  printf ("info: address space size before: %zu, after: %zu\n",
	  before, after);
  TEST_VERIFY (after < before + stack_size);

  xpthread_attr_destroy (&attr);

  return 0;
}

#include <support/test-driver.c>
