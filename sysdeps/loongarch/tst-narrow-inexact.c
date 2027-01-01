/* Test that narrowing operations do not treat saved inexact as a new exception.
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

#include <fenv.h>
#include <math.h>
#include <math-tests.h>
#include <support/check.h>

static int
do_test (void)
{
#ifdef FE_INEXACT
  if (!EXCEPTION_TESTS (double))
    FAIL_UNSUPPORTED ("double exceptions are not supported");

  volatile double x = 1.0;
  volatile double y = 0x1p-24;
  float ret;

  if (feraiseexcept (FE_INEXACT) != 0
      || fetestexcept (FE_INEXACT) != FE_INEXACT)
    FAIL_UNSUPPORTED ("FE_INEXACT is not supported");
  TEST_COMPARE (fesetround (FE_TONEAREST), 0);

  /* The exact sum is a midpoint between 1.0f and the next float.
     Round-to-nearest-even must return 1.0f even though FE_INEXACT was
     already set before the operation.  */
  ret = fadd (x, y);
  TEST_VERIFY_EXIT (ret == 1.0f);

  return 0;
#else
  FAIL_UNSUPPORTED ("FE_INEXACT is not defined");
#endif
}

#include <support/test-driver.c>
