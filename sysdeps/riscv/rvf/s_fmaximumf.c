/* fmaximumf().  RISC-V version.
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
   License along with the GNU C Library.  If not, see
   <https://www.gnu.org/licenses/>.  */

/* See s_fmaximum.c for a description of the semantics and of why the
   fast path is gated on Zfa; fmaxm.s implements maximum for single
   precision.  */

#ifdef __riscv_zfa

# include <math.h>
# include <libm-alias-float.h>

float
__fmaximumf (float x, float y)
{
  float res;
  asm ("fmaxm.s %0, %1, %2" : "=f" (res) : "f" (x), "f" (y));
  return res;
}
libm_alias_float (__fmaximum, fmaximum)

#else

# include <math-type-macros-float.h>
# include <s_fmaximum_template.c>

#endif
