/* Check LD_DEBUG=security output for a dependency without SHSTK.
   Copyright The GNU Toolchain Authors.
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

/* Linked against tst-cet-legacy-mod-1.so and tst-cet-legacy-mod-2.so,
   which lack SHSTK marking; the warning must name both.  */

#include <sys/platform/x86.h>

#include <support/check.h>

extern int in_dso_1 (void);
extern int in_dso_2 (void);

static int
do_test (void)
{
  /* CPU_FEATURE_ACTIVE (SHSTK) is false here under permissive: the
     dynamic linker has already disabled SHSTK at startup.  */
  if (!CPU_FEATURE_PRESENT (SHSTK))
    FAIL_UNSUPPORTED ("SHSTK is not supported by the CPU");

  TEST_COMPARE (in_dso_1 (), 0x1234678);
  TEST_COMPARE (in_dso_2 (), 0xbadbeef);
  return 0;
}

#include <support/test-driver.c>
