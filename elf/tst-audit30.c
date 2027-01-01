/* Test that unwinding through the lazy PLT resolver works (BZ #35074).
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
#include <support/test-driver.h>

int audit30_func1 (void);

static int
do_test (void)
{
  /* The first call to audit30_func1 goes through the PLT and triggers
     lazy binding: _dl_runtime_resolve -> _dl_fixup -> la_symbind64.
     Inside la_symbind64 the audit module runs backtrace(), which must
     unwind through the trampoline; if the trampoline CFI is broken,
     the module detects duplicated caller frames or a walk that stops
     before reaching libc's startup frame, and aborts, failing the
     test.

     The walk out to libc's startup frame requires an unwinder that
     locates unwind tables via _dl_find_object (GCC 12 or newer built
     against glibc 2.35 or newer).  With dl_iterate_phdr-based
     unwinders (older GCC, or newer GCC built against an older glibc)
     the walk stops at the calling frame even when the trampoline CFI
     is correct, and the test fails spuriously.  Confirmed on aarch64:
     a GCC 12 libgcc walks out to libc's startup frame, while a GCC
     8.3.1 libgcc (built against glibc 2.28) stops after the resolver
     frames.  */
#if !defined (__GNUC__) || __GNUC__ < 12
  /* The walk out to libc's startup frame requires an unwinder that
     locates unwind tables via _dl_find_object, which requires GCC 12
     or newer.  clang defines __GNUC__ as 4, so a clang-built test
     also takes this branch.  Testing the glibc the unwinder was
     linked against is not practical here; glibc itself requires GCC
     12 or newer, so this only matters when back-porting the test to
     older branches.  */
  return EXIT_UNSUPPORTED;
#endif
  TEST_COMPARE (audit30_func1 (), 42);
  return 0;
}

#include <support/test-driver.c>
