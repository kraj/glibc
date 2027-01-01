/* Check that the forking thread can be joined in the child of fork.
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
#include <stdlib.h>
#include <sys/wait.h>
#include <support/check.h>
#include <support/xthread.h>
#include <support/xunistd.h>

static pthread_t forker;

static void *
joiner (void *closure)
{
  void *ret = xpthread_join (forker);
  TEST_VERIFY (ret == closure);
  exit (0);
}

static void *
forker_thread (void *closure)
{
  pid_t pid = xfork ();
  if (pid == 0)
    {
      /* Fork from a thread other than the main one.  In a previous
	 implementation, __libc_start_call_main set 'joinstate' itself when
	 the main thread called pthread_exit, so a join on the main thread
	 did not depend on the kernel and would not trigger the bug.  */
      forker = pthread_self ();
      xpthread_create (NULL, joiner, closure);
      return closure;
    }

  int status;
  xwaitpid (pid, &status, 0);
  TEST_VERIFY (WIFEXITED (status));
  TEST_COMPARE (WEXITSTATUS (status), 0);
  return NULL;
}

static int
do_test (void)
{
  int value;
  xpthread_join (xpthread_create (NULL, forker_thread, &value));
  return 0;
}

#include <support/test-driver.c>
