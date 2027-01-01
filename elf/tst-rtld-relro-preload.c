/* Test LD_PRELOAD of a shared object without RELRO.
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

#include <dlfcn.h>
#include <support/check.h>
#include <support/xdlfcn.h>

/* Both tests run with LD_PRELOAD=tst-rtld-relro-mod-norelro.so.
   tst-rtld-relro-preload also sets glibc.rtld.require_relro=partial, so
   the preloaded object is ignored, and tst-rtld-relro-preload-default
   checks that it is loaded otherwise.  */
#ifndef RELRO_REQUIRED
# define RELRO_REQUIRED 1
#endif

static int
do_test (void)
{
#if RELRO_REQUIRED
  TEST_VERIFY (dlsym (RTLD_DEFAULT, "tst_rtld_relro_value") == NULL);
#else
  int (*value) (void) = xdlsym (RTLD_DEFAULT, "tst_rtld_relro_value");
  TEST_COMPARE (value (), 42);
#endif

  return 0;
}

#include <support/test-driver.c>
