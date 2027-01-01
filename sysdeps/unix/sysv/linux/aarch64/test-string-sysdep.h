/* Run the string tests on all supported SVE vector lengths.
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

#include <array_length.h>
#include <stdbool.h>
#include <stdio.h>
#include <support/check.h>
#include <sys/prctl.h>

/* The architecture only allows power of two vector lengths, from 128 to
   2048 bits.  */
static int sve_vl_bytes[5];

/* The kernel selects the largest supported vector length that is not larger
   than the requested one.  */
static inline bool
sve_set_vl (int vl)
{
  int r = prctl (PR_SVE_SET_VL, vl);
  return r >= 0 && (r & PR_SVE_VL_LEN_MASK) == vl;
}

static inline unsigned int
test_string_num_configs (void)
{
  int current = prctl (PR_SVE_GET_VL);
  if (current < 0)
    /* No SVE support.  */
    return 0;

  unsigned int count = 0;
  for (int i = 0; i < array_length (sve_vl_bytes); i++)
    if (sve_set_vl (16 << i))
      sve_vl_bytes[count++] = 16 << i;

  TEST_VERIFY_EXIT (prctl (PR_SVE_SET_VL,
			   current & (PR_SVE_VL_LEN_MASK
				      | PR_SVE_VL_INHERIT)) >= 0);
  return count;
}

static inline void
test_string_set_config (unsigned int config)
{
  int vl = sve_vl_bytes[config];
  printf ("info: SVE vector length: %d bits\n", vl * 8);
  TEST_VERIFY_EXIT (sve_set_vl (vl));
}
