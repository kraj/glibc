/* Check that the child of fork frees the stacks of the other threads.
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
#include <stdbool.h>
#include <stdint.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <support/check.h>
#include <support/xthread.h>
#include <support/xunistd.h>

static pthread_barrier_t barrier;

/* The address of an object on the stack of the blocker thread.  */
static void *blocker_object;

static void *
blocker (void *closure)
{
  char object;
  blocker_object = &object;
  /* Signal that the thread is running.  */
  xpthread_barrier_wait (&barrier);
  /* Wait until the main thread has forked.  */
  xpthread_barrier_wait (&barrier);
  return NULL;
}

static void *
noop (void *closure)
{
  return NULL;
}

static bool
page_mapped (void *page, size_t pagesize)
{
  void *p = mmap (page, pagesize, PROT_NONE,
		  MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
  if (p == MAP_FAILED)
    {
      TEST_COMPARE (errno, EEXIST);
      return true;
    }
  xmunmap (p, pagesize);
  /* Kernels without MAP_FIXED_NOREPLACE take PAGE as a hint and map
     elsewhere if it is in use.  */
  return p != page;
}

static int
do_test (void)
{
  xpthread_barrier_init (&barrier, NULL, 2);
  pthread_t thr = xpthread_create (NULL, blocker, NULL);
  xpthread_barrier_wait (&barrier);

  /* The page of an object on the stack of THR, which works for either
     direction of stack growth.  */
  uintptr_t pagesize = sysconf (_SC_PAGESIZE);
  void *page = (void *) ((uintptr_t) blocker_object & -pagesize);
  TEST_VERIFY_EXIT (page_mapped (page, pagesize));

  pid_t pid = xfork ();
  if (pid == 0)
    {
      /* THR does not exist in the child, so its stack is unused.  The
	 stack cache size is 0 (see Makefile), so releasing the stack of
	 a new thread also returns the stack of THR to the kernel.  */
      xpthread_join (xpthread_create (NULL, noop, NULL));
      TEST_VERIFY (!page_mapped (page, pagesize));
      _exit (0);
    }

  int status;
  xwaitpid (pid, &status, 0);
  TEST_VERIFY (WIFEXITED (status));
  TEST_COMPARE (WEXITSTATUS (status), 0);

  xpthread_barrier_wait (&barrier);
  xpthread_join (thr);
  xpthread_barrier_destroy (&barrier);

  return 0;
}

#include <support/test-driver.c>
