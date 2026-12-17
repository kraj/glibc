/* Check LD_DEBUG=security output for an executable without SHSTK.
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

/* Built with -fcf-protection=branch, so the executable is marked with
   IBT but not SHSTK; the warning must name it.  */

#include <sys/platform/x86.h>

#include <support/check.h>

static int
do_test (void)
{
  if (!CPU_FEATURE_PRESENT (SHSTK))
    FAIL_UNSUPPORTED ("SHSTK is not supported by the CPU");

  return 0;
}

#include <support/test-driver.c>
