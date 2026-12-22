/* Check that raise is not declared as leaf (BZ 26802).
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

#include <signal.h>
#include <unistd.h>
#include <unistd.h>

#include <support/check.h>
#include <support/xsignal.h>

/* These are static so the compiler knows that only this file accesses
   them.  */
static unsigned int state;
static unsigned int seen;

static void
handler (int sig)
{
  seen = state;
}

__attribute__ ((noinline))
static unsigned int
call_raise (void)
{
  if (raise (SIGUSR1) != 0)
    _exit (1);
  return 5;
}

__attribute__ ((noinline))
static unsigned int
call_gsignal (void)
{
  if (gsignal (SIGUSR1) != 0)
    _exit (1);
  return 5;
}

static int
do_test (void)
{
  xsignal (SIGUSR1, handler);

  seen = 0;
  state = 6;
  state = call_raise ();
  TEST_COMPARE (seen, 6);

  seen = 0;
  state = 7;
  state = call_gsignal ();
  TEST_COMPARE (seen, 7);

  return 0;
}

#include <support/test-driver.c>
