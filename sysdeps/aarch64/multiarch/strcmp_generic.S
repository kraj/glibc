/* A Generic Optimized strcmp implementation for AARCH64.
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

/* The actual strcmp code is in ../strcmp.S.  If we are
   building libc this file defines __strcmp_generic. Otherwise
   the include of ../strcmp.S will define the normal __strcmp
   entry points.  */

#include <sysdep.h>

#if IS_IN (libc)

# define STRCMP __strcmp_generic

/* Do not hide the generic versions of strcmp, we use them
   internally.  */
# undef libc_hidden_builtin_def
# define libc_hidden_builtin_def(name)

# ifdef SHARED
/* It doesn't make sense to send libc-internal strcmp calls through a PLT. */
	.globl __GI_strcmp; __GI_strcmp = __strcmp_generic
# endif

#endif

#include "../strcmp.S"
