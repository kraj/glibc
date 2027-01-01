/* Helpers for the LoongArch setjmp fs0-fs7 test.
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

#define FPR_SAVE_OFF (4 * SZREG)
#define FRAME_SIZE (FPR_SAVE_OFF + 8 * SZFREG)

/* void tst_setjmp_fs_helper (jmp_buf env,
			      const double expected[8],
			      const double clobber[8],
			      double actual[8]);  */

ENTRY (tst_setjmp_fs_helper)
	ADDI	sp, sp, -FRAME_SIZE
	cfi_adjust_cfa_offset (FRAME_SIZE)
	REG_S	ra, sp, 0 * SZREG
	cfi_rel_offset (1, 0 * SZREG)
	REG_S	a0, sp, 1 * SZREG
	/* a1 (expected) is unused after _setjmp, not saved.  */
	REG_S	a2, sp, 2 * SZREG
	REG_S	a3, sp, 3 * SZREG

	FREG_S	fs0, sp, FPR_SAVE_OFF + 0 * SZFREG
	cfi_rel_offset (56, FPR_SAVE_OFF + 0 * SZFREG)
	FREG_S	fs1, sp, FPR_SAVE_OFF + 1 * SZFREG
	cfi_rel_offset (57, FPR_SAVE_OFF + 1 * SZFREG)
	FREG_S	fs2, sp, FPR_SAVE_OFF + 2 * SZFREG
	cfi_rel_offset (58, FPR_SAVE_OFF + 2 * SZFREG)
	FREG_S	fs3, sp, FPR_SAVE_OFF + 3 * SZFREG
	cfi_rel_offset (59, FPR_SAVE_OFF + 3 * SZFREG)
	FREG_S	fs4, sp, FPR_SAVE_OFF + 4 * SZFREG
	cfi_rel_offset (60, FPR_SAVE_OFF + 4 * SZFREG)
	FREG_S	fs5, sp, FPR_SAVE_OFF + 5 * SZFREG
	cfi_rel_offset (61, FPR_SAVE_OFF + 5 * SZFREG)
	FREG_S	fs6, sp, FPR_SAVE_OFF + 6 * SZFREG
	cfi_rel_offset (62, FPR_SAVE_OFF + 6 * SZFREG)
	FREG_S	fs7, sp, FPR_SAVE_OFF + 7 * SZFREG
	cfi_rel_offset (63, FPR_SAVE_OFF + 7 * SZFREG)

	/* Load values into fs0 through fs7 before setjmp saves them.  */
	FREG_L	fs0, a1, 0
	FREG_L	fs1, a1, 8
	FREG_L	fs2, a1, 16
	FREG_L	fs3, a1, 24
	FREG_L	fs4, a1, 32
	FREG_L	fs5, a1, 40
	FREG_L	fs6, a1, 48
	FREG_L	fs7, a1, 56

	CALL	(_setjmp)
	bnez	a0, 1f

	/* Clobber fs0 through fs7 so longjmp must restore the saved values.  */
	REG_L	a0, sp, 2 * SZREG
	FREG_L	fs0, a0, 0
	FREG_L	fs1, a0, 8
	FREG_L	fs2, a0, 16
	FREG_L	fs3, a0, 24
	FREG_L	fs4, a0, 32
	FREG_L	fs5, a0, 40
	FREG_L	fs6, a0, 48
	FREG_L	fs7, a0, 56

	REG_L	a0, sp, 1 * SZREG
	LI	a1, 1
	CALL	(longjmp)

1:
	/* Store the fs0 through fs7 values restored by longjmp into actual.  */
	REG_L	a0, sp, 3 * SZREG
	FREG_S	fs0, a0, 0
	FREG_S	fs1, a0, 8
	FREG_S	fs2, a0, 16
	FREG_S	fs3, a0, 24
	FREG_S	fs4, a0, 32
	FREG_S	fs5, a0, 40
	FREG_S	fs6, a0, 48
	FREG_S	fs7, a0, 56

	REG_L	ra, sp, 0 * SZREG
	cfi_restore (1)
	FREG_L	fs0, sp, FPR_SAVE_OFF + 0 * SZFREG
	cfi_restore (56)
	FREG_L	fs1, sp, FPR_SAVE_OFF + 1 * SZFREG
	cfi_restore (57)
	FREG_L	fs2, sp, FPR_SAVE_OFF + 2 * SZFREG
	cfi_restore (58)
	FREG_L	fs3, sp, FPR_SAVE_OFF + 3 * SZFREG
	cfi_restore (59)
	FREG_L	fs4, sp, FPR_SAVE_OFF + 4 * SZFREG
	cfi_restore (60)
	FREG_L	fs5, sp, FPR_SAVE_OFF + 5 * SZFREG
	cfi_restore (61)
	FREG_L	fs6, sp, FPR_SAVE_OFF + 6 * SZFREG
	cfi_restore (62)
	FREG_L	fs7, sp, FPR_SAVE_OFF + 7 * SZFREG
	cfi_restore (63)
	ADDI	sp, sp, FRAME_SIZE
	cfi_adjust_cfa_offset (-FRAME_SIZE)
	jirl	zero, ra, 0
END (tst_setjmp_fs_helper)
