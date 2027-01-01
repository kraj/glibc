/* Test handling of printf modifiers.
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

#include <printf.h>
#include <stdio.h>
#include <wchar.h>

#include <support/check.h>

static int
do_test (void)
{
  /* Trigger the allocation of the __printf_modifier_table array.  */
  TEST_VERIFY_EXIT (register_printf_modifier (L"Z") >= 0);

  wchar_t buf[32];
  /* Check that __parse_one_specwc does not try to use the out-of-range
     (bigger than UCHAR_MAX) character after '%' as an index into
     __printf_modifier_table (bug 35065).  */
  int n = swprintf (buf, 32, L"%\U0010FFF0d", 1);
  for (int i = 0; i < n; i++)
    printf (" U+%04lX", (unsigned long) buf[i]);
  printf ("\n");
  return 0;
}

#include <support/test-driver.c>
