/* Test a program with a dependency with text relocations.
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

#include <stdint.h>
#include <support/check.h>

/* tst-rtld-textrel-mod.so is a DT_NEEDED dependency of this program, so
   it does not start with glibc.rtld.refuse_textrel=1, which
   tst-rtld-textrel-needed-deny checks.  */
uintptr_t tst_rtld_textrel_value (void);
const void *tst_rtld_textrel_location (void);

static int
do_test (void)
{
  TEST_COMPARE (tst_rtld_textrel_value (),
		(uintptr_t) tst_rtld_textrel_location ());
  return 0;
}

#include <support/test-driver.c>
