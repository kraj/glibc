/* Test glibc.rtld.bind_now with a dependency with an undefined symbol.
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

#include <support/check.h>

/* tst-rtld-bind-now-mod.so is a DT_NEEDED dependency of this program and
   has an undefined symbol, so the program only starts with lazy binding.
   With glibc.rtld.bind_now=1 the loader refuses to start it, which
   tst-rtld-bind-now-needed-deny checks.  It has its own Makefile rule,
   instead of using the generic -TUNABLES support, because the latter would
   report the expected exit status (127) as a failure.  */
int tst_rtld_bind_now_value (void);

static int
do_test (void)
{
  TEST_COMPARE (tst_rtld_bind_now_value (), 42);
  return 0;
}

#include <support/test-driver.c>
