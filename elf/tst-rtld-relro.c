/* Test the glibc.rtld.require_relro tunable with dlopen.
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
#include <dlfcn.h>
#include <stdio.h>
#include <support/xdlfcn.h>

#include "dl-tunables.h"
#include "tst-rtld-relro.h"

static const struct
{
  const char *name;
  bool relro;
  bool now;
} modules[] =
{
  { "tst-rtld-relro-mod-norelro.so", false, false },
  { "tst-rtld-relro-mod-lazy.so", true, false },
  { "tst-rtld-relro-mod-now.so", true, true },
};

/* Check dlopen of the modules with glibc.rtld.require_relro set to
   LEVEL.  */
static void
check_modules (TUNABLE_ENUM_TYPE (glibc, rtld, require_relro) level)
{
  for (size_t i = 0; i < array_length (modules); i++)
    {
      const char *name = modules[i].name;
      /* The error with which LEVEL rejects the module, if any.  */
      const char *error = NULL;
      if (level != TUNABLE_ENUM (glibc, rtld, require_relro, none)
	  && !modules[i].relro)
	error = ": RELRO is required [glibc.rtld.require_relro]";
      else if (level == TUNABLE_ENUM (glibc, rtld, require_relro, full)
	       && !modules[i].now)
	error = ": full RELRO is required [glibc.rtld.require_relro=full]";

      void *h = dlopen (name, RTLD_NOW);
      if (error != NULL)
	{
	  if (h != NULL)
	    FAIL_EXIT1 ("dlopen (\"%s\") succeeded", name);
	  const char *err = dlerror ();
	  printf ("info: dlopen (\"%s\"): %s\n", name, err);
	  TEST_VERIFY (strstr (err, error) != NULL);
	}
      else
	{
	  if (h == NULL)
	    FAIL_EXIT1 ("dlopen (\"%s\"): %s", name, dlerror ());

	  /* Check that the module was linked as expected.  */
	  struct link_map *l;
	  TEST_COMPARE (dlinfo (h, RTLD_DI_LINKMAP, &l), 0);
	  check_relro_info (l->l_name, modules[i].relro, modules[i].now);

	  int (*value) (void) = xdlsym (h, "tst_rtld_relro_value");
	  TEST_COMPARE (value (), 42);
	  xdlclose (h);
	}
    }
}

#ifndef RELRO_CHECK_MODULES_ONLY

# ifndef RELRO_LEVEL
#  define RELRO_LEVEL partial
# endif

static int
do_test (void)
{
  check_modules (TUNABLE_ENUM (glibc, rtld, require_relro, RELRO_LEVEL));
  return 0;
}

# include <support/test-driver.c>
#endif
