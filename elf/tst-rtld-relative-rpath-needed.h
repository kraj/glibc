/* Directory for the programs with a relative search path.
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

#include <stdlib.h>
#include <support/support.h>
#include <support/temp_file.h>
#include <support/xunistd.h>

/* The helper programs have the relative DT_RUNPATH or DT_RPATH RELATIVE_DIR,
   which the dynamic loader resolves against the current directory, and a
   DT_NEEDED dependency on LIB, the soname of tst-rtld-relative-rpath-lib.so.
   No file of that name exists in any other search directory, so the programs
   only start if the relative entry is used.  */
#define RELATIVE_DIR "tst-rtld-relative-rpath-dir"
#define LIB "libtst-rtld-relative-rpath.so"

/* Create RELATIVE_DIR/LIB in a new temporary directory whose name starts
   with PREFIX, and make it the current directory.  */
static void
create_relative_rpath_dir (const char *prefix)
{
  char *dir = support_create_temp_directory (prefix);
  char *lib = xasprintf ("%s/elf/tst-rtld-relative-rpath-lib.so",
			 support_objdir_root);

  char *reldir = xasprintf ("%s/%s", dir, RELATIVE_DIR);
  xmkdir (reldir, 0700);
  add_temp_file (reldir);
  char *link = xasprintf ("%s/%s", reldir, LIB);
  xsymlink (lib, link);
  add_temp_file (link);

  xchdir (dir);

  free (link);
  free (reldir);
  free (lib);
  free (dir);
}
