/* Check that __assert does not crash before printing the message.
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

#undef NDEBUG
#include <assert.h>
#include <signal.h>
#include <string.h>

#include <support/capture_subprocess.h>
#include <support/check.h>

static void
call___assert (void *closure)
{
  /* The function has no argument for the function name.  */
  __assert ("legacy assertion", "tst-assert-legacy.c", 42);
}

static int
do_test (void)
{
  struct support_capture_subprocess result
    = support_capture_subprocess (call___assert, NULL);
  support_capture_subprocess_check (&result, "__assert", -SIGABRT,
				    sc_allow_stderr);
  TEST_VERIFY (strstr (result.err.buffer,
		       "tst-assert-legacy.c:42: "
		       "Assertion `legacy assertion' failed.\n") != NULL);
  support_capture_subprocess_free (&result);

  return 0;
}

#include <support/test-driver.c>
