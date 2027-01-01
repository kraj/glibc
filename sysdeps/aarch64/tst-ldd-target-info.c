/* Test to check target info in ldd output.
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

#pragma GCC target("branch-protection=standard")

extern int fun_none (void);

#ifdef HAS_BTI
extern int fun_bti (void);
#endif

#ifdef HAS_PAC
extern int fun_pac (void);
#endif

#ifdef HAS_GCS
extern int fun_gcs (void);
#endif

static int
do_test (void)
{
  return fun_none ()
#ifdef HAS_BTI
  + fun_bti ()
#endif
#ifdef HAS_PAC
  + fun_pac ()
#endif
#ifdef HAS_GCS
  + fun_gcs ()
#endif
  /* This test is not meant to be run.  */
  + 1;
}

#include <support/test-driver.c>
