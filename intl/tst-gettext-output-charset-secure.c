/* Test that OUTPUT_CHARSET is ignored in AT_SECURE programs.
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

/* OUTPUT_CHARSET selects the charset that every translated message,
   including translated printf formats, is converted to.  The invoker
   of a set-user-ID or set-group-ID program must not be able to choose
   it.  The test re-executes itself as an SGID program with
   OUTPUT_CHARSET set and checks that the variable is removed from the
   environment and that gettext ignores it even if the program sets it
   again.  The catalog and the locale both use UTF-8, so the expected
   translation needs no gconv module (GCONV_PATH is ignored in the
   SGID child as well).  */

#include <libintl.h>
#include <locale.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <support/capture_subprocess.h>
#include <support/check.h>
#include <support/support.h>
#include <support/test-driver.h>

static char MAGIC_ARGUMENT[] = "run-actual-test";

/* ASCII is a builtin gconv charset; with it the translation differs
   from the UTF-8 one.  */
static const char output_charset[] = "ANSI_X3.4-1968//TRANSLIT";
static const char cheese_utf8[] = "K\303\244se";

static const char *
translate (void)
{
  unsetenv ("LANGUAGE");
  xsetlocale (LC_ALL, "de_DE.UTF-8");
  textdomain ("outcharset");
  bindtextdomain ("outcharset", OBJPFX "domaindir");
  return gettext ("cheese");
}

static int
do_test (void)
{
  /* Sanity check: without AT_SECURE, OUTPUT_CHARSET is used.  */
  TEST_VERIFY_EXIT (setenv ("OUTPUT_CHARSET", output_charset, 1) == 0);
  const char *s = translate ();
  TEST_VERIFY (strcmp (s, "cheese") != 0);
  TEST_VERIFY (strcmp (s, cheese_utf8) != 0);
  for (const char *p = s; *p != '\0'; ++p)
    TEST_VERIFY ((unsigned char) *p < 0x80);

  support_capture_subprogram_self_sgid (MAGIC_ARGUMENT);

  return 0;
}

static void
alternative_main (int argc, char **argv)
{
  if (argc == 2 && strcmp (argv[1], MAGIC_ARGUMENT) == 0)
    {
      if (getgid () == getegid ())
	/* This can happen if the file system is mounted nosuid.  */
	FAIL_UNSUPPORTED ("SGID failed: GID and EGID match (%jd)\n",
			  (intmax_t) getgid ());

      /* The dynamic loader removes OUTPUT_CHARSET (and LOCPATH) from
	 the environment of AT_SECURE programs.  */
      if (getenv ("OUTPUT_CHARSET") != NULL)
	FAIL_EXIT (3, "OUTPUT_CHARSET not filtered out: %s\n",
		   getenv ("OUTPUT_CHARSET"));

      /* gettext must ignore the variable even if the program puts it
	 back.  LOCPATH is trusted here because the program sets it.  */
      if (setenv ("OUTPUT_CHARSET", output_charset, 1) != 0
	  || setenv ("LOCPATH", LOCPATH_DIR, 1) != 0)
	FAIL_EXIT (4, "setenv failed\n");

      const char *s = translate ();
      if (strcmp (s, cheese_utf8) != 0)
	FAIL_EXIT (5, "unexpected translation \"%s\"\n", s);

      support_record_failure_barrier ();
      exit (EXIT_SUCCESS);
    }
}

#define PREPARE alternative_main
#include <support/test-driver.c>
