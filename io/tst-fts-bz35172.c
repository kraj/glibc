/* Check that fts_children returns stat information (BZ 35172).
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
#include <errno.h>
#include <fcntl.h>
#include <fts.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <support/check.h>
#include <support/support.h>
#include <support/temp_file.h>
#include <support/xunistd.h>

static const struct
{
  const char *name;
  int physical;
  int logical;
} entries[] =
  {
    { "dangling", FTS_SL, FTS_SLNONE },
    { "dir", FTS_D, FTS_D },
    { "file", FTS_F, FTS_F },
    { "link", FTS_SL, FTS_F },
  };

static void
do_prepare (int argc, char **argv)
{
  char *tempdir = support_create_temp_directory ("tst-fts-bz35172-");
  xchdir (tempdir);
  free (tempdir);

  xmkdir ("dir", 0755);
  add_temp_file ("dir");
  int fd = xopen ("file", O_WRONLY | O_CREAT | O_EXCL, 0644);
  xwrite (fd, "testing...\n", 12);
  xclose (fd);
  add_temp_file ("file");
  xsymlink ("file", "link");
  add_temp_file ("link");
  xsymlink ("missing", "dangling");
  add_temp_file ("dangling");
}
#define PREPARE do_prepare

static int
compare_name (const FTSENT **a, const FTSENT **b)
{
  return strcmp ((*a)->fts_name, (*b)->fts_name);
}

/* Check ENT, a file in the working directory, against stat or lstat. If
   DEFERRED, ENT may also be FTS_NSOK, with either no type in st_mode or the
   type of the directory entry.  Use fts_name, since with FTS_NOCHDIR the
   fts_accpath of an fts_children entry points to the path buffer, which then
   holds the parent.  */
static void
check_entry (const FTSENT *ent, int options, bool deferred)
{
  size_t i;
  for (i = 0; i < array_length (entries); i++)
    if (strcmp (ent->fts_name, entries[i].name) == 0)
      break;
  if (i == array_length (entries))
    {
      FAIL ("unexpected entry: %s", ent->fts_name);
      return;
    }

  struct stat st;
  xlstat (ent->fts_name, &st);
  if (deferred && ent->fts_info == FTS_NSOK)
    {
      mode_t type = ent->fts_statp->st_mode & S_IFMT;
      if (type != 0 && type != (st.st_mode & S_IFMT))
	FAIL ("%s: st_mode %#o for FTS_NSOK, lstat st_mode %#o",
	      ent->fts_name, (unsigned int) ent->fts_statp->st_mode,
	      (unsigned int) st.st_mode);
      return;
    }

  int expected = ((options & FTS_LOGICAL) != 0
		  ? entries[i].logical : entries[i].physical);
  if (ent->fts_info != expected)
    {
      FAIL ("%s: fts_info %d, expected %d", ent->fts_name, ent->fts_info,
	    expected);
      return;
    }
  if ((options & FTS_LOGICAL) != 0 && expected != FTS_SLNONE)
    xstat (ent->fts_name, &st);
  TEST_COMPARE (ent->fts_statp->st_dev, st.st_dev);
  TEST_COMPARE (ent->fts_statp->st_ino, st.st_ino);
  TEST_COMPARE (ent->fts_statp->st_mode, st.st_mode);
  TEST_COMPARE (ent->fts_statp->st_size, st.st_size);
}

/* fts_children of the root directory "." after fts_read returned it.  */
static void
check_children (int options, bool sort)
{
  printf ("info: children options=%#x sort=%d\n", options, sort);

  char *paths[] = { (char *) ".", NULL };
  FTS *fts = fts_open (paths, options, sort ? compare_name : NULL);
  TEST_VERIFY_EXIT (fts != NULL);
  FTSENT *ent = fts_read (fts);
  TEST_VERIFY_EXIT (ent != NULL);
  TEST_COMPARE (ent->fts_info, FTS_D);

  bool deferred = options & FTS_DEFER_STAT;
  size_t n = 0;
  for (ent = fts_children (fts, 0); ent != NULL; ent = ent->fts_link, n++)
    check_entry (ent, options, deferred);
  TEST_COMPARE (n, array_length (entries));

  /* fts_read returns the entries of the list with stat information.  */
  n = 0;
  while ((ent = fts_read (fts)) != NULL)
    if (ent->fts_level == 1 && ent->fts_info != FTS_DP)
      {
	check_entry (ent, options, false);
	n++;
      }
  TEST_COMPARE (errno, 0);
  TEST_COMPARE (n, array_length (entries));
  TEST_COMPARE (fts_close (fts), 0);
}

/* fts_children of the root list, before the first fts_read.  */
static void
check_roots (int options, bool sort)
{
  printf ("info: roots options=%#x sort=%d\n", options, sort);

  char *paths[array_length (entries) + 1];
  for (size_t i = 0; i < array_length (entries); i++)
    paths[i] = (char *) entries[i].name;
  paths[array_length (entries)] = NULL;
  FTS *fts = fts_open (paths, options, sort ? compare_name : NULL);
  TEST_VERIFY_EXIT (fts != NULL);

  bool deferred = options & FTS_DEFER_STAT;
  size_t n = 0;
  FTSENT *ent;
  for (ent = fts_children (fts, 0); ent != NULL; ent = ent->fts_link, n++)
    check_entry (ent, options, deferred);
  TEST_COMPARE (n, array_length (entries));

  n = 0;
  while ((ent = fts_read (fts)) != NULL)
    if (ent->fts_level == FTS_ROOTLEVEL && ent->fts_info != FTS_DP)
      {
	check_entry (ent, options, false);
	n++;
      }
  TEST_COMPARE (errno, 0);
  TEST_COMPARE (n, array_length (entries));
  TEST_COMPARE (fts_close (fts), 0);
}

static int
do_test (void)
{
  static const int walks[] = { FTS_PHYSICAL, FTS_LOGICAL };
  static const int flags[] = { 0, FTS_NOCHDIR, FTS_CWDFD, FTS_DEFER_STAT };
  for (size_t w = 0; w < array_length (walks); w++)
    for (size_t f = 0; f < array_length (flags); f++)
      {
	check_children (walks[w] | flags[f], true);
	check_children (walks[w] | flags[f], false);

	check_roots (walks[w] | flags[f], true);
	check_roots (walks[w] | flags[f], false);
      }

  return 0;
}

#include <support/test-driver.c>
