/* Test loading shared objects with different LoongArch float ABIs.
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
   License along with the GNU C Library.  If not, see
   <https://www.gnu.org/licenses/>.  */

#include <fcntl.h>
#include <support/check.h>
#include <support/support.h>
#include <support/xdlfcn.h>
#include <support/xunistd.h>

/* A successful same-ABI load provides the reference result for check_reject
   below, general dlopen functionality is covered by other tests.  */
static void
check_load (const char *name)
{
  char *path = xasprintf ("%s/elf/%s", support_objdir_root, name);
  void *handle = xdlopen (path, RTLD_NOW | RTLD_LOCAL);
  double (*test_get_double) (void) = xdlsym (handle, "test_get_double");
  if (test_get_double () != 2.0)
    FAIL_EXIT1 ("test_get_double %s returned an unexpected value", name);

  xdlclose (handle);
}

static void
check_reject (const char *name)
{
  char *path = xasprintf ("%s/elf/%s", support_objdir_root, name);

  /* Ensure that the expected load failure is not caused by a missing file.  */
  int fd = xopen (path, O_RDONLY, 0);
  xclose (fd);

  void *handle = dlopen (path, RTLD_NOW | RTLD_LOCAL);
  if (handle != NULL)
    {
      dlclose (handle);
      FAIL_EXIT1 ("%s should not be loaded", name);
    }

  if (dlerror () == NULL)
    FAIL_EXIT1 ("%s was rejected without error message", name);
}

static int
do_test (void)
{
  check_load ("tst-dlopen-abi-mod-same.so");
  check_reject ("tst-dlopen-abi-mod-other.so");
  return 0;
}

#include <support/test-driver.c>
