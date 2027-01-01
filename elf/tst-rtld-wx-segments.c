/* Test the glibc.rtld.refuse_rwx_segments tunable.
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

#include <dlfcn.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <support/capture_subprocess.h>
#include <support/check.h>
#include <support/subprocess.h>
#include <support/support.h>
#include <support/xdlfcn.h>

#include "tst-rtld-wx-segments.h"

static int restart;
#define CMDLINE_OPTIONS \
  { "restart", no_argument, &restart, 1 },

/* Run with glibc.rtld.refuse_rwx_segments=1 and MODULE in LD_PRELOAD.  */
static int
handle_restart (void)
{
  /* The preloaded module is ignored.  */
  TEST_VERIFY (dlsym (RTLD_DEFAULT, "tst_rtld_wx_segments_value") == NULL);

  void *h = dlopen (MODULE, RTLD_NOW);
  TEST_VERIFY (h == NULL);
  const char *err = dlerror ();
  TEST_VERIFY_EXIT (err != NULL);
  printf ("info: dlopen error: %s\n", err);
  TEST_VERIFY (strstr (err, "writable and executable segments are not allowed"
		       " [glibc.rtld.refuse_rwx_segments=1]") != NULL);
  return 0;
}

static int
do_test (void)
{
  if (restart)
    return handle_restart ();

  /* The module is loaded by default.  */
  void *h = xdlopen (MODULE, RTLD_NOW);
  int (*value) (void) = xdlsym (h, "tst_rtld_wx_segments_value");
  TEST_COMPARE (value (), 42);

  struct wx_objects objs = find_wx_objects ();
  TEST_VERIFY (objs.module);
  xdlclose (h);

  /* Some ABIs, such as HPPA and SPARC, place the PLT in a writable and
     executable segment, so the respawned test would not start.  */
  if (objs.count != 0)
    FAIL_UNSUPPORTED ("loaded objects have writable and executable segments");

  /* Run the test again with the tunable set, under the built loader.
     Expect the program to run, with the preloaded MODULE ignored, and
     handle_restart checks that dlopen of MODULE fails.  */
  char *program = xasprintf ("%s/elf/tst-rtld-wx-segments",
			     support_objdir_root);
  char *args[] =
    { program, (char *) "--direct", (char *) "--restart", NULL };
  char *preload = xasprintf ("LD_PRELOAD=%s/elf/%s", support_objdir_root,
			     MODULE);
  char *env[] =
    {
      (char *) "GLIBC_TUNABLES=glibc.rtld.refuse_rwx_segments=1",
      preload,
      NULL
    };
  struct support_spawn_wrapped *w = support_spawn_wrap (program, args, env, 0);
  struct support_capture_subprocess result
    = support_capture_subprogram (w->path, w->argv, w->envp);
  support_spawn_wrapped_free (w);
  support_capture_subprocess_check (&result, "tst-rtld-wx-segments", 0,
				    sc_allow_stdout | sc_allow_stderr);
  fputs (result.out.buffer, stdout);
  printf ("info: stderr: %s", result.err.buffer);
  TEST_VERIFY (strstr (result.err.buffer,
		       "cannot be preloaded (writable and executable segments"
		       " are not allowed [glibc.rtld.refuse_rwx_segments=1]):"
		       " ignored") != NULL);
  support_capture_subprocess_free (&result);
  free (preload);
  free (program);

  return 0;
}

#include <support/test-driver.c>
