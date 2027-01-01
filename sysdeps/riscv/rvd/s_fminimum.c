/* fminimum().  RISC-V version.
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
   fast path is gated on Zfa; fminm.d implements minimum for double
   precision.  */

#ifdef __riscv_zfa

# include <math.h>
# include <libm-alias-double.h>

double
__fminimum (double x, double y)
{
  double res;
  asm ("fminm.d %0, %1, %2" : "=f" (res) : "f" (x), "f" (y));
  return res;
}
libm_alias_double (__fminimum, fminimum)

#else

# include <math-type-macros-double.h>
# include <s_fminimum_template.c>

#endif
