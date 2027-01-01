/* Check that the forking thread can be joined after a single-threaded fork.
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
#include <sys/wait.h>
#include <support/check.h>
#include <support/xthread.h>
#include <support/xunistd.h>

static pthread_t main_thread;
static pthread_t forker_thread;

static void *
joiner (void *ignored)
{
  TEST_VERIFY (xpthread_join (forker_thread) == &forker_thread);
  return NULL;
}

static void *
forker (void *ignored)
{
  forker_thread = pthread_self ();
  TEST_VERIFY (xpthread_join (main_thread) == &main_thread);
  /* The process is now single-threaded.  */
  pid_t pid = xfork ();
  if (pid == 0)
    {
      /* After single-threaded fork, calling pthread_create is defined
	 according to POSIX.  */
      xpthread_create (NULL, joiner, NULL);
      pthread_exit (&forker_thread);
    }
  int status;
  TEST_COMPARE (xwaitpid (pid, &status, 0), pid);
  TEST_VERIFY (WIFEXITED (status));
  TEST_COMPARE (WEXITSTATUS (status), 0);
  return NULL;
}

static int
do_test (void)
{
  main_thread = pthread_self ();
  xpthread_create (NULL, forker, NULL);
  pthread_exit (&main_thread);
  return 0;
}

#include <support/test-driver.c>
