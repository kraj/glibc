/* RISC-V RVV based memcmp.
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
#include <sys/asm.h>

#ifndef MEMCMP
# define MEMCMP memcmp
#endif

#define result a0

#define src1 a0
#define src2 a1
#define num a2

#define ivl a3
#define char1 a4
#define char2 a5
#define offset t0

#define ELEM_LMUL_SETTING m8
#define vdata1 v0
#define vdata2 v8
#define vmask v16

ENTRY (MEMCMP)
.option push
.option arch, +v
    beqz num, L(equal)
L(loop):
    vsetvli ivl, num, e8, ELEM_LMUL_SETTING, ta, ma

    vle8.v vdata1, (src1)
    vle8.v vdata2, (src2)

    vmsne.vv vmask, vdata1, vdata2
    sub num, num, ivl
    vfirst.m offset, vmask

    bgez offset, L(found)

    add src1, src1, ivl
    add src2, src2, ivl

    bnez num, L(loop)

L(equal):
    li result, 0
    ret
L(found):
    /* src1/src2 still point at the chunk bases when this branch is taken,
       so the differing bytes can be loaded directly.  */
    add src1, src1, offset
    add src2, src2, offset
    lbu char1, 0(src1)
    lbu char2, 0(src2)
    sub result, char1, char2
    ret
.option pop
END (MEMCMP)
libc_hidden_builtin_def(memcmp)
#ifdef weak_alias
#undef bcmp
weak_alias (MEMCMP, bcmp)
#endif

#undef __memcmpeq
strong_alias (MEMCMP, __memcmpeq)
libc_hidden_builtin_def (MEMCMP)
libc_hidden_def (__memcmpeq)
