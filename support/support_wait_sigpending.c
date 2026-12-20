/* Wait until a signal is pending.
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

#include <sched.h>
#include <signal.h>
#include <stdbool.h>
#include <support/check.h>
#include <support/xsignal.h>

void
support_wait_sigpending (int signo)
{
  while (true)
    {
      sigset_t set;
      if (sigpending (&set) != 0)
	FAIL_EXIT1 ("sigpending: %m");
      int ret = sigismember (&set, signo);
      if (ret < 0)
	FAIL_EXIT1 ("sigismember (%d): %m", signo);
      if (ret)
	break;
      sched_yield ();
    }
}
