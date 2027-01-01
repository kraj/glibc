/* Test that __libc_freeres releases all registered printf modifiers.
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

#include <mcheck.h>
#include <printf.h>
#include <support/check.h>

/* mtrace calls __libc_freeres at exit, so any registered modifier that
   is not released shows up as a leak in the -mem.out check.  */

static int
do_test (void)
{
  mtrace ();

  /* The first and the last usable entries of the modifier table
     (entry 0 cannot be used, a modifier cannot start with a null
     character).  */
  TEST_VERIFY (register_printf_modifier (L"\x01") > 0);
  TEST_VERIFY (register_printf_modifier (L"\xff") > 0);

  return 0;
}

#include <support/test-driver.c>
