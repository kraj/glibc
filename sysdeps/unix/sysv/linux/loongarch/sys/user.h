/* struct user_regs_struct definition for LoongArch.
   Copyright (C) 2022-2026 Free Software Foundation, Inc.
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

#ifndef _SYS_USER_H
#define _SYS_USER_H 1

#include <stdint.h>

/* The kernel keeps the general-purpose and special registers in
   unsigned long slots (struct user_pt_regs), so this structure is
   360 bytes on LP64 and 180 bytes on ILP32.  The kernel's
   struct user_pt_regs is declared __attribute__ ((aligned (8))), which
   adds four bytes of tail padding on ILP32; those bytes carry no
   register data.  The GPR register set transferred by
   PTRACE_GETREGSET with NT_PRSTATUS, and the register area of a core
   file, are ELF_NGREG * sizeof (unsigned long) bytes long, which is
   exactly the size of this structure.  */
struct user_regs_struct
{
  /* Saved main processor registers.  */
  unsigned long int regs[32];

  /* Saved special registers.  */
  unsigned long int orig_a0;
  unsigned long int csr_era;
  unsigned long int csr_badv;
  unsigned long int reserved[10];
};

struct user_fp_struct {
  uint64_t    fpr[32];
  uint64_t    fcc;
  uint32_t    fcsr;
};

#endif /* _SYS_USER_H */
