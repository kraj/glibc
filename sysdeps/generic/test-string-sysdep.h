/* Hooks to run the string tests on different system configurations.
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

/* Return the number of configurations the string functions should be
   tested on.  If it is less than two, the test runs once and
   test_string_set_config is not called.  */
static inline unsigned int
test_string_num_configs (void)
{
  return 0;
}

/* Switch the calling process to configuration CONFIG, which is less than
   the value returned by test_string_num_configs.  It is called on a new
   process for each configuration.  */
static inline void
test_string_set_config (unsigned int config)
{
}
