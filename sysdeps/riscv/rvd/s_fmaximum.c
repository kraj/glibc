/* fmaximum().  RISC-V version.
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

/* fmaximum is the IEEE 754-2019 maximum operation: like fmaximum_num but
   NaN-propagating, so a NaN operand yields a quiet NaN result, and a
   signaling NaN also raises the invalid exception.  Zfa's fmaxm.d
   implements it in a single instruction; without Zfa no instruction
   implements it, so use the generic implementation.  */

#ifdef __riscv_zfa

# include <math.h>
# include <libm-alias-double.h>

double
__fmaximum (double x, double y)
{
  double res;
  asm ("fmaxm.d %0, %1, %2" : "=f" (res) : "f" (x), "f" (y));
  return res;
}
libm_alias_double (__fmaximum, fmaximum)

#else

# include <math-type-macros-double.h>
# include <s_fmaximum_template.c>

#endif
