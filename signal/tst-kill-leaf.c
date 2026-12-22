/* Check that the functions that send a signal are not declared as leaf.
   Copyright (C) 2026 Free Software Foundation, Inc.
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
#include <signal.h>
#include <unistd.h>

#include <support/check.h>
#include <support/xsignal.h>

/* These are static so the compiler knows that only this file accesses
   them.  */
static unsigned int state;
static unsigned int seen;

/* Set if the function is not supported.  */
static volatile int unsupported;

static void
handler (int sig)
{
  seen = state;
}

__attribute__ ((noinline))
static unsigned int
call_kill (void)
{
  if (kill (getpid (), SIGUSR1) != 0)
    _exit (1);
  return 5;
}

/* The test driver runs the test in its own process group.  */
__attribute__ ((noinline))
static unsigned int
call_killpg (void)
{
  if (killpg (getpgrp (), SIGUSR1) != 0)
    _exit (1);
  return 5;
}

__attribute__ ((noinline))
static unsigned int
call_sigqueue (void)
{
  int r = sigqueue (getpid (), SIGUSR1, (union sigval) { 0 });
  if (r == -1 && errno == ENOSYS)
    unsupported = 1;
  else if (r != 0)
    _exit (1);
  return 5;
}

__attribute__ ((noinline))
static unsigned int
call_pthread_kill (void)
{
  if (pthread_kill (pthread_self (), SIGUSR1) != 0)
    _exit (1);
  return 5;
}

__attribute__ ((noinline))
static unsigned int
call_pthread_sigqueue (void)
{
  int r = pthread_sigqueue (pthread_self (), SIGUSR1, (union sigval) { 0 });
  if (r == ENOSYS)
    unsupported = 1;
  else if (r != 0)
    _exit (1);
  return 5;
}

static int
do_test (void)
{
  xsignal (SIGUSR1, handler);

  seen = 0;
  state = 6;
  state = call_kill ();
  TEST_COMPARE (seen, 6);

  if (getpgrp () == getpid ())
    {
      seen = 0;
      state = 7;
      state = call_killpg ();
      TEST_COMPARE (seen, 7);
    }

  seen = 0;
  state = 8;
  state = call_sigqueue ();
  if (!unsupported)
    TEST_COMPARE (seen, 8);
  unsupported = 0;

  seen = 0;
  state = 9;
  state = call_pthread_kill ();
  TEST_COMPARE (seen, 9);

  seen = 0;
  state = 10;
  state = call_pthread_sigqueue ();
  if (!unsupported)
    TEST_COMPARE (seen, 10);
  unsupported = 0;

  return 0;
}

#include <support/test-driver.c>
