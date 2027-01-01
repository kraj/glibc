/* Test glibc.rtld.ignore_relative_rpath with the main program search path.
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <support/capture_subprocess.h>
#include <support/check.h>
#include <support/subprocess.h>
#include <support/support.h>

#include "tst-rtld-relative-rpath-needed.h"

static void
prepare (int argc, char **argv)
{
  create_relative_rpath_dir ("tst-rtld-relative-rpath-needed-");
}

static void
check_program (const char *program, const char *tunables)
{
  char *path = xasprintf ("%s/elf/%s", support_objdir_root, program);
  char *args[] = { path, NULL };
  char *env[] = { (char *) tunables, NULL };

  printf ("info: running %s %s\n", program, tunables ?: "");
  struct support_spawn_wrapped *w = support_spawn_wrap (path, args, env, 0);
  struct support_capture_subprocess result
    = support_capture_subprogram (w->path, w->argv, w->envp);
  support_spawn_wrapped_free (w);
  if (tunables == NULL)
    support_capture_subprocess_check (&result, program, 0, sc_allow_none);
  else
    {
      support_capture_subprocess_check (&result, program, 127,
					sc_allow_stderr);
      printf ("info: stderr: %s", result.err.buffer);
      TEST_VERIFY (strstr (result.err.buffer,
			   LIB ": cannot open shared object file") != NULL);
    }
  support_capture_subprocess_free (&result);
  free (path);
}

static int
do_test (void)
{
  static const char *const programs[] =
    {
      "tst-rtld-relative-rpath-needed-runpath",
      "tst-rtld-relative-rpath-needed-rpath",
    };
  for (size_t i = 0; i < array_length (programs); i++)
    {
      check_program (programs[i], NULL);
      check_program (programs[i],
		     "GLIBC_TUNABLES=glibc.rtld.ignore_relative_rpath=1");
    }

  return 0;
}

#define PREPARE prepare
#include <support/test-driver.c>
