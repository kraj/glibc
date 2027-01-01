/* Check pthread_detach and pthread_join on the parent's threads in the
   child of fork.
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

#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>
#include <support/check.h>
#include <support/support.h>
#include <support/xthread.h>
#include <support/xunistd.h>

enum { nthreads = 4 };

static pthread_barrier_t barrier;

static void *
blocker (void *closure)
{
  /* Wait until the main thread has forked.  */
  xpthread_barrier_wait (&barrier);
  return closure;
}

static void *
noop (void *closure)
{
  return closure;
}

static void
do_one_test (bool running, bool join)
{
  printf ("info: %s threads, %s\n", running ? "running" : "exited",
	  join ? "pthread_join" : "pthread_detach");

  pthread_t threads[nthreads];
  for (int i = 0; i < nthreads; i++)
    threads[i] = xpthread_create (NULL, running ? blocker : noop, NULL);
  if (!running)
    /* The threads are joinable, so their stacks stay in use after they
       exit.  */
    support_wait_for_thread_exit ();

  pid_t pid = xfork ();
  if (pid == 0)
    {
      /* The threads do not exist in the child, and fork moved their stacks to
	 the stack cache.  Although calling pthread_detach or pthread_join on
	 them is undefined, some programs rely on it working.  The stack cache
	 size is 0 (see Makefile), so a call that queued a stack again would
	 unmap the stacks of the threads that follow.  */
      for (int i = 0; i < nthreads; i++)
	if (join)
	  xpthread_join (threads[i]);
	else
	  TEST_COMPARE (pthread_detach (threads[i]), 0);

      /* Check that the stack cache is still usable.  */
      xpthread_join (xpthread_create (NULL, noop, NULL));
      _exit (0);
    }

  int status;
  xwaitpid (pid, &status, 0);
  TEST_VERIFY (WIFEXITED (status));
  TEST_COMPARE (WEXITSTATUS (status), 0);

  if (running)
    xpthread_barrier_wait (&barrier);
  for (int i = 0; i < nthreads; i++)
    xpthread_join (threads[i]);
}

static int
do_test (void)
{
  xpthread_barrier_init (&barrier, NULL, nthreads + 1);

  for (int running = 0; running < 2; running++)
    for (int join = 0; join < 2; join++)
      do_one_test (running, join);

  xpthread_barrier_destroy (&barrier);

  return 0;
}

#include <support/test-driver.c>
