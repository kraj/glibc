/* Abort handler for compiler-rt internal errors.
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

#include <stdlib.h>

/* The compiler-rt routines linked into libc.so, such as the
   __gcc_personality_v0 used by the cleanup handlers, call
   __compilerrt_abort_impl on internal errors.  The compiler-rt weak
   definition calls abort through the PLT, so define it here to call
   the hidden abort instead.  */
void __compilerrt_abort_impl (const char *file, int line,
			      const char *function)
  __attribute__ ((__noreturn__)) attribute_hidden;

void
__compilerrt_abort_impl (const char *file, int line, const char *function)
{
  abort ();
}
