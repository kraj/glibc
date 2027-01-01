/* Configure optimized libm functions.  RISC-V version.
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

#ifndef RISCV_MATH_PRIVATE_H
#define RISCV_MATH_PRIVATE_H 1

#include <math-use-builtins.h>
#include <stdint.h>

#if USE_ROUND_BUILTIN
# define TOINT_INTRINSICS 1

static inline double
roundtoint (double x)
{
  return __builtin_round (x);		/* Zfa: single fround.d.  */
}

static inline int32_t
converttoint (double x)
{
  int32_t r;
  asm ("fcvt.w.d %0, %1, rmm" : "=r" (r) : "f" (x));
  return r;
}
#endif /* USE_ROUND_BUILTIN */

#include_next <math_private.h>

#endif /* RISCV_MATH_PRIVATE_H  */
