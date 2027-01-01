/* Check that exit and quick_exit are not declared as leaf (BZ 35180).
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

#include <stdlib.h>
#include <unistd.h>

#include <support/check.h>
#include <support/xunistd.h>

/* These are static so the compiler knows that only this file accesses
   them.  If exit or quick_exit were leaf functions, they could not run
   the handlers below and the store before the call would be dead.  */
static unsigned int counter;
static unsigned int state;

static void
handler (void)
{
  _exit (state == 6 ? 0 : 1);
}

static void
on_exit_handler (int status, void *arg)
{
  handler ();
}

__attribute__ ((destructor))
static void
destructor (void)
{
  /* Only the destructor subtest sets the state.  */
  if (state != 0)
    handler ();
}

__attribute__ ((noinline))
static unsigned int
call_exit (void)
{
  if (++counter)
    exit (2);
  return 5;
}

__attribute__ ((noinline))
static unsigned int
call_quick_exit (void)
{
  if (++counter)
    quick_exit (2);
  return 5;
}

static void
check_child (pid_t pid)
{
  int status;
  xwaitpid (pid, &status, 0);
  TEST_COMPARE (status, 0);
}

static int
do_test (void)
{
  pid_t pid = xfork ();
  if (pid == 0)
    {
      TEST_COMPARE (atexit (handler), 0);
      state = 6;
      state = call_exit ();
      _exit (3);
    }
  check_child (pid);

  pid = xfork ();
  if (pid == 0)
    {
      TEST_COMPARE (on_exit (on_exit_handler, NULL), 0);
      state = 6;
      state = call_exit ();
      _exit (3);
    }
  check_child (pid);

  pid = xfork ();
  if (pid == 0)
    {
      state = 6;
      state = call_exit ();
      _exit (3);
    }
  check_child (pid);

  pid = xfork ();
  if (pid == 0)
    {
      TEST_COMPARE (at_quick_exit (handler), 0);
      state = 6;
      state = call_quick_exit ();
      _exit (3);
    }
  check_child (pid);

  return 0;
}

#include <support/test-driver.c>
