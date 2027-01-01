/* Test that setjmp and longjmp handle LoongArch fs0 through fs7.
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

#include <setjmp.h>
#include <string.h>
#include <support/check.h>
#include <support/test-driver.h>

extern void tst_setjmp_fs_helper (jmp_buf env, const double expected[8],
				  const double clobber[8],
				  double actual[8]);

static void
test_setjmp_longjmp (void)
{
  jmp_buf env;
  static const double expected[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
  static const double clobber[8] = { 11, 12, 13, 14, 15, 16, 17, 18 };
  double actual[8];

  memset (env, 0, sizeof (env));
  /* Pass env to both setjmp and longjmp.  Before setjmp, load expected into
     fs0-fs7 so setjmp saves those values in the jmp_buf's __fpregs member.
     Before longjmp, load clobber into fs0-fs7.  longjmp should restore the
     saved values, which are then stored in actual.  */
  tst_setjmp_fs_helper (env, expected, clobber, actual);

  /* This is the regression check: setjmp must store fs0-fs7 at the __fpregs
     offset defined by the C jmp_buf layout.  */
  TEST_COMPARE_BLOB (env[0].__jmpbuf[0].__fpregs,
		     sizeof (env[0].__jmpbuf[0].__fpregs),
		     expected, sizeof (expected));

  /* This only checks that setjmp and longjmp use the same offset.  It does
     not validate that offset against the C layout, because the old code
     passes when both sides use the same incorrect offset.  */
  TEST_COMPARE_BLOB (actual, sizeof (actual),
		     expected, sizeof (expected));
}

static int
do_test (void)
{
  test_setjmp_longjmp ();
  return 0;
}

#include <support/test-driver.c>
