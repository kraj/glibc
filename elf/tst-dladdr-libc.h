/* Test helper for identifying the libc mapping via dladdr ().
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

#ifndef _TST_DLADDR_LIBC_H
#define _TST_DLADDR_LIBC_H

#include <dlfcn.h>
#include <gnu/lib-names.h>
#include <stdbool.h>
#include <string.h>

/* Return true if ADDR belongs to the libc mapping.  The libc object is
   identified by matching dladdr ()'s file name against the LIBC_SO
   soname macro; the soname is not the same on all ports (e.g. alpha
   uses libc.so.6.1), so a hard-coded soname is not portable.  */
static inline bool
addr_in_libc (const void *addr)
{
  Dl_info info;
  return dladdr (addr, &info) != 0
	 && strstr (info.dli_fname, LIBC_SO) != NULL;
}

#endif /* _TST_DLADDR_LIBC_H */
