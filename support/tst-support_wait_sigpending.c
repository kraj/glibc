/* Test support_wait_sigpending.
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

#include <errno.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <support/check.h>
#include <support/xsignal.h>
#include <support/xunistd.h>

static int
do_test (void)
{
  sigset_t set;
  sigemptyset (&set);
  sigaddset (&set, SIGUSR1);
  sigaddset (&set, SIGUSR2);
  xpthread_sigmask (SIG_BLOCK, &set, NULL);

  /* A signal that is already pending.  */
  xraise (SIGUSR1);
  support_wait_sigpending (SIGUSR1);

  /* A signal sent later by another process.  */
  pid_t ppid = getpid ();
  pid_t pid = xfork ();
  if (pid == 0)
    {
      usleep (100 * 1000);
      if (kill (ppid, SIGUSR2) != 0)
	FAIL_EXIT1 ("kill (%d, SIGUSR2): %m", ppid);
      _exit (0);
    }
  support_wait_sigpending (SIGUSR2);

  /* Neither signal was consumed: each can be accepted once, and then
     none is pending.  */
  const struct timespec zero = { 0, 0 };
  sigset_t one;
  sigemptyset (&one);
  sigaddset (&one, SIGUSR1);
  TEST_COMPARE (sigtimedwait (&one, NULL, &zero), SIGUSR1);
  sigemptyset (&one);
  sigaddset (&one, SIGUSR2);
  TEST_COMPARE (sigtimedwait (&one, NULL, &zero), SIGUSR2);
  errno = 0;
  TEST_COMPARE (sigtimedwait (&set, NULL, &zero), -1);
  TEST_COMPARE (errno, EAGAIN);

  int status;
  xwaitpid (pid, &status, 0);
  TEST_COMPARE (status, 0);

  return 0;
}

#include <support/test-driver.c>
