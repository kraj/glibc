/* Test the dynamic loader hardening tunables set in /etc/tunables.conf.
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
#include <dl-hardened.h>
#include <link.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/auxv.h>
#include <unistd.h>
#include <support/capture_subprocess.h>
#include <support/check.h>
#include <support/support.h>
#include <support/temp_file.h>
#include <support/xstdio.h>
#include <support/xunistd.h>

#include "tst-rtld-relative-rpath-needed.h"
#include "tst-rtld-wx-segments.h"

/* The programs and shared objects used by the test are in the build
   directory, which test-container makes available at the same path.  */

/* Count in *CLOSURE the loaded objects, other than the vDSO, that may
   require an executable stack.  */
static int
count_execstack_objects (struct dl_phdr_info *info, size_t size,
			 void *closure)
{
  ElfW(Addr) vdso = getauxval (AT_SYSINFO_EHDR);
  bool is_vdso = false;
  bool execstack = true;

  for (ElfW(Half) i = 0; i < info->dlpi_phnum; i++)
    {
      const ElfW(Phdr) *ph = &info->dlpi_phdr[i];
      if (ph->p_type == PT_LOAD)
	{
	  ElfW(Addr) start = info->dlpi_addr + ph->p_vaddr;
	  if (vdso != 0 && vdso >= start && vdso - start < ph->p_memsz)
	    is_vdso = true;
	}
      else if (ph->p_type == PT_GNU_STACK)
	execstack = (ph->p_flags & PF_X) != 0;
    }

  /* Without PT_GNU_STACK, the stack permissions depend on the ABI.  */
  if (execstack && !is_vdso)
    {
      printf ("info: %s may require an executable stack\n",
	      info->dlpi_name[0] != '\0' ? info->dlpi_name : "<main program>");
      ++*(int *) closure;
    }

  return 0;
}

static void
run_ldconfig (void *closure)
{
  char *prog = xasprintf ("%s/ldconfig", support_install_rootsbindir);
  char *args[] = { prog, NULL };

  execv (args[0], args);
  FAIL_EXIT1 ("execv: %m");
}

static void
check_program (const char *program, const char *module, int status,
	       const char *message)
{
  char *path = xasprintf ("%s/elf/%s", support_objdir_root, program);
  char *modpath = NULL;
  if (module != NULL)
    modpath = xasprintf ("%s/elf/%s", support_objdir_root, module);
  char *argv[] = { path, modpath, NULL };

  printf ("info: running %s %s\n", program, module != NULL ? module : "");
  struct support_capture_subprocess result
    = support_capture_subprogram (path, argv, NULL);
  if (message == NULL)
    support_capture_subprocess_check (&result, program, 0, sc_allow_stdout);
  else
    {
      support_capture_subprocess_check (&result, program, status,
					sc_allow_stdout | sc_allow_stderr);
      if (strstr (result.out.buffer, message) == NULL
	  && strstr (result.err.buffer, message) == NULL)
	FAIL ("%s: message \"%s\" not found\nstdout: %s\nstderr: %s",
	      program, message, result.out.buffer, result.err.buffer);
    }

  support_capture_subprocess_free (&result);
  free (modpath);
  free (path);
}

/* Whether glibc.rtld.refuse_rwx_segments=1 and glibc.rtld.execstack=0 are
   set and checked.  */
static bool check_wx;
static bool check_execstack;

/* Run from a directory where the relative DT_RUNPATH of
   tst-rtld-relative-rpath-needed-runpath finds its dependency, and check
   that the program starts by default.  */
static void
prepare_relative_rpath (void)
{
  create_relative_rpath_dir ("tst-rtld-hardening-conf-");
  check_program ("tst-rtld-relative-rpath-needed-runpath", NULL, 0, NULL);
}

/* Write CONTENTS to /etc/tunables.conf and run ldconfig to add it to the
   cache.  ldconfig must print WARNING, if not NULL, and nothing else.  */
static void
write_tunables_conf (const char *contents, const char *warning)
{
  char *conf = xasprintf ("%s/tunables.conf", support_sysconfdir_prefix);
  FILE *fp = xfopen (conf, "w");
  TEST_VERIFY_EXIT (fputs (contents, fp) >= 0);
  xfclose (fp);
  free (conf);

  struct support_capture_subprocess result
    = support_capture_subprocess (run_ldconfig, NULL);
  support_capture_subprocess_check (&result, "ldconfig", 0,
				    (warning != NULL
				     ? sc_allow_stdout : sc_allow_none));
  if (warning != NULL)
    TEST_COMPARE_STRING (result.out.buffer, warning);
  support_capture_subprocess_free (&result);
}

/* Write the individual settings to /etc/tunables.conf.  */
static void
do_prepare (int argc, char **argv)
{
  /* Some ABIs, such as HPPA and SPARC, place the PLT in a writable and
     executable segment, so glibc.rtld.refuse_rwx_segments=1 would reject
     every program.  Likewise, glibc.rtld.execstack=0 would reject every
     program if the objects require an executable stack.  */
  check_wx = find_wx_objects ().count == 0;
  int execstack = 0;
  dl_iterate_phdr (count_execstack_objects, &execstack);
  check_execstack = EXECSTACK_SUPPORTED && execstack == 0;

  prepare_relative_rpath ();

  xmkdirp ("/var/cache/ldconfig", 0777);

  /* Non-overridable settings that also apply to AT_SECURE processes.  */
  char *conf = xasprintf ("-*glibc.rtld.require_pie=1\n"
			  "-*glibc.rtld.refuse_textrel=1\n"
			  "-*glibc.rtld.bind_now=1\n"
			  "-*glibc.rtld.ignore_relative_rpath=1\n"
			  "-*glibc.rtld.require_relro=partial\n"
			  "%s%s",
			  (check_wx
			   ? "-*glibc.rtld.refuse_rwx_segments=1\n" : ""),
			  check_execstack ? "-*glibc.rtld.execstack=0\n" : "");
  write_tunables_conf (conf, NULL);
  free (conf);
}

/* Check that the settings in /etc/tunables.conf reject the programs and
   shared objects, unless TEXTREL_EXCEPTION allows the program with text
   relocations.  WX and EXECSTACK tell whether
   glibc.rtld.refuse_rwx_segments and glibc.rtld.execstack are set.  */
static void
check_programs (bool wx, bool execstack, bool textrel_exception)
{
  /* The environment can not override the settings, and setting
     glibc.rtld.enable_secure runs the programs as AT_SECURE.  */
  static const char *const tunables[] =
    {
      "glibc.rtld.hardened=0:glibc.rtld.require_pie=0"
      ":glibc.rtld.refuse_textrel=0:glibc.rtld.refuse_rwx_segments=0"
      ":glibc.rtld.bind_now=0:glibc.rtld.ignore_relative_rpath=0"
      ":glibc.rtld.execstack=1:glibc.rtld.require_relro=none",
      "glibc.rtld.enable_secure=1",
    };
  for (size_t i = 0; i < array_length (tunables); i++)
    {
      printf ("info: GLIBC_TUNABLES=%s\n", tunables[i]);
      setenv ("GLIBC_TUNABLES", tunables[i], 1);

      check_program ("tst-rtld-hardening-conf-helper", NULL, 0, NULL);

      check_program ("tst-rtld-require-pie-nopie", NULL, 127,
		     "Fatal glibc error: non-PIE executable is not allowed");

      check_program ("tst-rtld-hardening-conf-helper",
		     "tst-rtld-bind-now-mod.so", 1,
		     "undefined symbol: tst_rtld_bind_now_undefined");

#if TEXTREL_SUPPORTED
      if (textrel_exception)
	check_program ("tst-rtld-hardening-conf-helper-textrel", NULL, 0,
		       NULL);
      else
	check_program ("tst-rtld-hardening-conf-helper-textrel", NULL, 127,
		       "Fatal glibc error: text relocations (TEXTRELs) are not"
		       " allowed");
      check_program ("tst-rtld-hardening-conf-helper",
		     "tst-rtld-textrel-mod.so", 1,
		     "text relocations (TEXTRELs) are not allowed");
#endif

      if (wx)
	{
	  check_program ("tst-rtld-hardening-conf-helper-wx", NULL, 127,
			 "Fatal glibc error: writable and executable segments"
			 " are not allowed");
	  check_program ("tst-rtld-hardening-conf-helper", MODULE, 1,
			 "writable and executable segments are not allowed");
	}

      if (execstack)
	check_program ("tst-rtld-hardening-conf-helper-execstack", NULL, 127,
		       "Fatal glibc error: executable stack is not allowed");

      check_program ("tst-rtld-hardening-conf-helper-norelro", NULL, 127,
		     "Fatal glibc error: RELRO is required");
      check_program ("tst-rtld-hardening-conf-helper",
		     "tst-rtld-relro-mod-norelro.so", 1,
		     ": RELRO is required");

      check_program ("tst-rtld-relative-rpath-needed-runpath", NULL, 127,
		     LIB ": cannot open shared object file");
    }
}

static int
do_test (void)
{
  check_programs (check_wx, check_execstack, false);

  /* The same settings through glibc.rtld.hardened, with an exception for
     the program with text relocations, which the environment can not
     make.  The environment can not relax an overridable setting either,
     and an invalid setting, which ldconfig warns about, does not disable
     the hardened value.  */
  char *warning = xasprintf ("%s/tunables.conf:3: Warning: invalid value yes"
			     " for tunable glibc.rtld.require_relro.\n",
			     support_sysconfdir_prefix);
  write_tunables_conf ("-*glibc.rtld.hardened=1\n"
		       "*glibc.rtld.bind_now=1\n"
		       /* Not a valid value (none, partial or full), so the
			  hardened value, partial, still applies.  */
		       "-*glibc.rtld.require_relro=yes\n"
		       "[proc:tst-rtld-hardening-conf-helper-textrel]\n"
		       "*glibc.rtld.refuse_textrel=0\n", warning);
  free (warning);
  check_programs (check_wx && !DL_HARDENED_SKIP_RWX_SEGMENTS,
		  check_execstack && !DL_HARDENED_SKIP_EXECSTACK, true);

  return 0;
}

#define PREPARE do_prepare
#include <support/test-driver.c>
