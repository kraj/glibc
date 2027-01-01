/* Check that pidfd_send_signal is not declared as leaf.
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
#include <signal.h>
#include <sys/pidfd.h>
#include <unistd.h>

#include <support/check.h>
#include <support/xsignal.h>

/* These are static so the compiler knows that only this file accesses
   them.  */
static unsigned int state;
static unsigned int seen;

static int pidfd;

static void
handler (int sig)
{
  seen = state;
}

__attribute__ ((noinline))
static unsigned int
call_pidfd_send_signal (void)
{
  if (pidfd_send_signal (pidfd, SIGUSR1, NULL, 0) != 0)
    _exit (1);
  return 5;
}

static int
do_test (void)
{
  pidfd = pidfd_open (getpid (), 0);
  if (pidfd == -1)
    {
      if (errno == ENOSYS)
	FAIL_UNSUPPORTED ("kernel does not support pidfd_open, skipping test");
      FAIL_EXIT1 ("pidfd_open: %m");
    }

  xsignal (SIGUSR1, handler);

  seen = 0;
  state = 6;
  state = call_pidfd_send_signal ();
  TEST_COMPARE (seen, 6);

  return 0;
}

#include <support/test-driver.c>
