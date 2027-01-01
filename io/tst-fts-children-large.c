/* Check fts_children on a directory with many entries.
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

#include <errno.h>
#include <fcntl.h>
#include <fts.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <support/check.h>
#include <support/support.h>
#include <support/temp_file.h>
#include <support/xunistd.h>

/* Without a comparison function, fts_read reads a directory in batches
   of 100000 entries.  */
enum { entries = 100001 };

static void
do_prepare (int argc, char **argv)
{
  char *tempdir = support_create_temp_directory ("tst-fts-children-large-");
  xchdir (tempdir);
  free (tempdir);

  xmkdir ("dir", 0700);
  add_temp_file ("dir");
  char target[sizeof "dir/000000"] = "";
  for (int i = 0; i < entries; i++)
    {
      char name[sizeof target];
      snprintf (name, sizeof name, "dir/%06d", i);
      /* Hard links are faster to create and save inodes on disk file
	 systems.  Use a new file if no more links are allowed.  */
      if (target[0] == '\0' || link (target, name) != 0)
	{
	  if (target[0] != '\0' && errno != EMLINK)
	    FAIL_EXIT1 ("link (\"%s\", \"%s\"): %m", target, name);
	  xclose (xopen (name, O_WRONLY | O_CREAT | O_EXCL, 0600));
	  strcpy (target, name);
	}
      add_temp_file (name);
    }
}
#define PREPARE do_prepare

static void
check_walk (int instr)
{
  printf ("info: instr=%#x\n", instr);

  /* Only the number of entries matters.  */
  char *paths[] = { (char *) "dir", NULL };
  FTS *fts = fts_open (paths, FTS_PHYSICAL | FTS_NOSTAT, NULL);
  TEST_VERIFY_EXIT (fts != NULL);
  FTSENT *ent = fts_read (fts);
  TEST_VERIFY_EXIT (ent != NULL);
  TEST_COMPARE (ent->fts_info, FTS_D);

  int n = 0;
  for (ent = fts_children (fts, instr); ent != NULL; ent = ent->fts_link)
    n++;
  TEST_COMPARE (n, entries);

  /* fts_read must still visit all the entries, after it discards the
     list of names for FTS_NAMEONLY.  */
  n = 0;
  while ((ent = fts_read (fts)) != NULL)
    if (ent->fts_level == 1)
      n++;
  TEST_COMPARE (errno, 0);
  TEST_COMPARE (n, entries);
  TEST_COMPARE (fts_close (fts), 0);
}

static int
do_test (void)
{
  check_walk (0);
  check_walk (FTS_NAMEONLY);

  return 0;
}

/* The removal of the files also counts toward the timeout.  */
#define TIMEOUT 100
#include <support/test-driver.c>
