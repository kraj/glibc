/* Enumerate available IFUNC implementations of a function.  AARCH64 version.
   Copyright (C) 2017-2026 Free Software Foundation, Inc.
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

#include <assert.h>
#include <string.h>
#include <wchar.h>
#include <ldsodefs.h>
#include <ifunc-impl-list.h>
#include <init-arch.h>
#include <stdio.h>

size_t
__libc_ifunc_impl_list (const char *name, struct libc_ifunc_impl *array,
			size_t max)
{
  size_t i = max;

  INIT_ARCH ();

  IFUNC_IMPL (i, name, memchr,
	      IFUNC_IMPL_ADD (array, i, memchr, sve2 && !mte, __memchr_sve2)
	      IFUNC_IMPL_ADD (array, i, memchr, true, __memchr_generic))
  IFUNC_IMPL (i, name, memcmp,
	      IFUNC_IMPL_ADD (array, i, memcmp, sve, __memcmp_kunpeng950)
	      IFUNC_IMPL_ADD (array, i, memcmp, sve, __memcmp_sve)
	      IFUNC_IMPL_ADD (array, i, memcmp, true, __memcmp_generic))
  IFUNC_IMPL (i, name, memcpy,
	      IFUNC_IMPL_ADD (array, i, memcpy, true, __memcpy_oryon1)
	      IFUNC_IMPL_ADD (array, i, memcpy, sve, __memcpy_a64fx)
	      IFUNC_IMPL_ADD (array, i, memcpy, sve, __memcpy_sve)
	      IFUNC_IMPL_ADD (array, i, memcpy, sve, __memcpy_kunpeng950)
	      IFUNC_IMPL_ADD (array, i, memcpy, mops, __memcpy_mops)
	      IFUNC_IMPL_ADD (array, i, memcpy, true, __memcpy_generic))
  IFUNC_IMPL (i, name, memmove,
	      IFUNC_IMPL_ADD (array, i, memmove, true, __memmove_oryon1)
	      IFUNC_IMPL_ADD (array, i, memmove, sve, __memmove_a64fx)
	      IFUNC_IMPL_ADD (array, i, memmove, sve, __memmove_sve)
	      IFUNC_IMPL_ADD (array, i, memmove, mops, __memmove_mops)
	      IFUNC_IMPL_ADD (array, i, memmove, true, __memmove_generic))
  IFUNC_IMPL (i, name, memset,
	      IFUNC_IMPL_ADD (array, i, memset, zva_size == 64, __memset_zva64)
	      IFUNC_IMPL_ADD (array, i, memset, zva_size == 64, __memset_oryon1)
	      IFUNC_IMPL_ADD (array, i, memset, true, __memset_kunpeng)
	      IFUNC_IMPL_ADD (array, i, memset, sve && zva_size == 256, __memset_a64fx)
	      IFUNC_IMPL_ADD (array, i, memset, sve && zva_size == 64, __memset_sve_zva64)
	      IFUNC_IMPL_ADD (array, i, memset, mops, __memset_mops)
	      IFUNC_IMPL_ADD (array, i, memset, true, __memset_generic))
  IFUNC_IMPL (i, name, strchr,
	      IFUNC_IMPL_ADD (array, i, strchr, sve2 && !mte, __strchr_sve2)
	      IFUNC_IMPL_ADD (array, i, strchr, true, __strchr_generic))
  IFUNC_IMPL (i, name, strchrnul,
	      IFUNC_IMPL_ADD (array, i, strchrnul, sve2 && !mte, __strchrnul_sve2)
	      IFUNC_IMPL_ADD (array, i, strchrnul, true, __strchrnul_generic))
  IFUNC_IMPL (i, name, strcmp,
	      IFUNC_IMPL_ADD (array, i, strcmp, sve && !mte, __strcmp_sve)
	      IFUNC_IMPL_ADD (array, i, strcmp, true, __strcmp_generic))
  IFUNC_IMPL (i, name, strlen,
	      IFUNC_IMPL_ADD (array, i, strlen, sve2 && !mte, __strlen_sve2)
	      IFUNC_IMPL_ADD (array, i, strlen, !mte, __strlen_asimd)
	      IFUNC_IMPL_ADD (array, i, strlen, true, __strlen_generic))
  return 0;
}
