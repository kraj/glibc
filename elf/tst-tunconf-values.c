/* Test the validation of the values in /etc/tunables.conf by ldconfig.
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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <support/capture_subprocess.h>
#include <support/check.h>
#include <support/support.h>
#include <support/xmemstream.h>
#include <support/xstdio.h>
#include <support/xunistd.h>

struct entry
{
  /* The line in /etc/tunables.conf is NAME=VALUE.  */
  const char *name;
  const char *value;
  /* Whether ldconfig accepts the value.  */
  bool valid;
  /* The value of the tunable that ld.so --list-tunables then prints.  */
  const char *listed;
};

static const struct entry entries1[] =
{
  /* Numbers are parsed as in GLIBC_TUNABLES.  */
  { "glibc.malloc.tcache_count", "0x10", true, "0x10" },
  { "glibc.malloc.mxfast", "010", true, "0x8" },
  /* The whole value must be a number.  */
  { "glibc.malloc.mmap_max", "1abc", false, "0" },
  /* Values out of range are ignored.  */
  { "glibc.malloc.perturb", "256", false, "0" },
  { "glibc.rtld.hardened", "2", false, "0" },
  /* A tunable with named values only accepts the names.  */
  { "glibc.rtld.require_relro", "1", false, "none" },
};

static const struct entry entries2[] =
{
  { "glibc.rtld.require_relro", "partial", true, "partial" },
  { "glibc.malloc.perturb", "-1", false, "0" },
};

static void
run_ldconfig (void *closure)
{
  char *prog = xasprintf ("%s/ldconfig", support_install_rootsbindir);
  char *args[] = { prog, NULL };

  execv (args[0], args);
  FAIL_EXIT1 ("execv: %m");
}

/* Return true if OUTPUT has a line that starts with PREFIX.  */
static bool
has_line (const char *output, const char *prefix)
{
  size_t len = strlen (prefix);
  for (const char *p = output; p != NULL; p = strchr (p, '\n'))
    {
      if (*p == '\n')
	p++;
      if (strncmp (p, prefix, len) == 0)
	return true;
    }
  return false;
}

/* Write the N ENTRIES to /etc/tunables.conf, run ldconfig, and check its
   warnings and the resulting values of the tunables.  */
static void
check_entries (const struct entry *entries, size_t n)
{
  char *conf = xasprintf ("%s/tunables.conf", support_sysconfdir_prefix);
  FILE *fp = xfopen (conf, "w");
  struct xmemstream warnings;
  xopen_memstream (&warnings);
  for (size_t i = 0; i < n; i++)
    {
      fprintf (fp, "%s=%s\n", entries[i].name, entries[i].value);
      if (!entries[i].valid)
	fprintf (warnings.out,
		 "%s:%zu: Warning: invalid value %s for tunable %s.\n",
		 conf, i + 1, entries[i].value, entries[i].name);
    }
  xfclose (fp);
  xfclose_memstream (&warnings);

  struct support_capture_subprocess result
    = support_capture_subprocess (run_ldconfig, NULL);
  support_capture_subprocess_check (&result, "ldconfig", 0, sc_allow_stdout);
  TEST_COMPARE_STRING (result.out.buffer, warnings.buffer);
  support_capture_subprocess_free (&result);

  char *args[] = { (char *) support_objdir_elf_ldso,
		   (char *) "--list-tunables", NULL };
  result = support_capture_subprogram (args[0], args, NULL);
  support_capture_subprocess_check (&result, "ld.so --list-tunables", 0,
				    sc_allow_stdout);
  for (size_t i = 0; i < n; i++)
    {
      char *line = xasprintf ("%s: %s (", entries[i].name,
			      entries[i].listed);
      if (!has_line (result.out.buffer, line))
	FAIL ("no line \"%s\" in ld.so --list-tunables output", line);
      free (line);
    }
  support_capture_subprocess_free (&result);

  free (warnings.buffer);
  free (conf);
}

static int
do_test (void)
{
  xmkdirp ("/var/cache/ldconfig", 0777);

  check_entries (entries1, array_length (entries1));
  check_entries (entries2, array_length (entries2));

  return 0;
}

#include <support/test-driver.c>
