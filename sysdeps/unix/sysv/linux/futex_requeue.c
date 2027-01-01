/* Requeue threads waiting on a futex.  Linux implementation.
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

#include <errno.h>
#include <sys/futex.h>
#include <futex-internal.h>

int
futex_requeue (uint32_t *futexp, uint32_t expected, int nwake,
	       uint32_t *targetp, int nrequeue, unsigned int flags)
{
  int r;
  /* Kernels older than Linux 4.15 do not reject negative counts.  */
  if (__glibc_unlikely (!__futex_check_flags (flags)
			|| nwake < 0 || nrequeue < 0))
    r = -EINVAL;
  else
    r = INTERNAL_SYSCALL_CALL (lll_futex, futexp, FUTEX_CMP_REQUEUE | flags,
			       nwake, nrequeue, targetp, expected);
  if (__glibc_unlikely (r < 0))
    {
      __set_errno (-r);
      return -1;
    }
  return r;
}
