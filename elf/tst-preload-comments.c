/* Test that comments in /etc/ld.so.preload are ignored.
   Copyright The GNU Toolchain Authors.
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
#include <dlfcn.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include <support/capture_subprocess.h>
#include <support/check.h>
#include <support/support.h>
#include <support/xunistd.h>

#define PRELOAD_FILE "/etc/ld.so.preload"
#define MOD "/tst-preload-comments-mod.so"

static int restart;
#define CMDLINE_OPTIONS \
  { "restart", no_argument, &restart, 1 },

static const struct
{
  const char *what;
  const char *content;
  /* True if MOD is named outside a comment.  */
  bool loaded;
} tests[] =
  {
    { "no comment", MOD "\n", true },
    { "one comment", "# " MOD "\n", false },
    { "two short comments", "# a\n# b\n", false },
    { "second comment shorter than the first",
      "# The object on the next line is disabled.\n"
      "# " MOD "\n", false },
    { "second comment without a space",
      "# The object on the next line is disabled.\n"
      "#" MOD "\n", false },
    /* Both lines have the same length.  */
    { "second comment as long as the first",
      "# The next line is disabled...\n"
      "# " MOD "\n", false },
    { "second comment without a newline",
      "# The object on the next line is disabled.\n"
      "# " MOD, false },
    { "object between comments",
      "# The object on the next line is enabled.\n"
      MOD " # Comment after an object.\n"
      "# Last comment.\n", true },
  };

/* Run in the child: exit with status 0 if MOD has been preloaded, and
   with status 1 if not.  */
static int
handle_restart (void)
{
  return dlopen (MOD, RTLD_NOW | RTLD_NOLOAD) == NULL;
}

static int
do_test (int argc, char *argv[])
{
  if (restart)
    return handle_restart ();

  char *spargv[] = { argv[0], (char *) "--direct", (char *) "--restart",
		     NULL };

  for (size_t i = 0; i < array_length (tests); ++i)
    {
      printf ("info: %s\n", tests[i].what);
      support_write_file_string (PRELOAD_FILE, tests[i].content);

      /* A name that is taken from a comment and cannot be loaded results
	 in an error message on standard error.  */
      struct support_capture_subprocess result
	= support_capture_subprogram (spargv[0], spargv, NULL);
      support_capture_subprocess_check (&result, tests[i].what,
					tests[i].loaded ? 0 : 1,
					sc_allow_none);
      support_capture_subprocess_free (&result);
    }

  xunlink (PRELOAD_FILE);
  return 0;
}

#define TEST_FUNCTION_ARGV do_test
#include <support/test-driver.c>
