/* A generic optimized strchrnul implementation for AArch64.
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

#include <sysdep.h>

#if IS_IN (libc)

# define STRCHRNUL __strchrnul_generic

/* Do not hide the generic version of strchrnul, we use it internally.  */
# undef hidden_def
# define hidden_def(name)

# undef weak_alias
# define weak_alias(a, b)

# ifdef SHARED
/* It doesn't make sense to send libc-internal strchrnul calls through a PLT.  */
	.globl __GI___strchrnul; __GI___strchrnul = __strchrnul_generic
# endif
#endif

#include "../strchrnul.S"
