/* Audit module used by tst-audit30 (BZ #35074): la_symbind64 runs inside
   _dl_fixup while _dl_runtime_resolve is still on the stack, so
   backtrace() here must unwind through the resolver trampoline.  If the
   trampoline CFI is broken (the caller CFA off by the 16 bytes pushed by
   the PLT header), the unwind either crashes, stops early, or produces
   duplicated caller frames; all of those fail the test.
   Copyright (C) 2026 Free Software Foundation, Inc.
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

#include <execinfo.h>
#include <link.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned int
la_version (unsigned int v)
{
  return v;
}

unsigned int
la_objopen (struct link_map *l, Lmid_t lmid, uintptr_t *cookie)
{
  return LA_FLG_BINDTO | LA_FLG_BINDFROM;
}

uintptr_t
la_symbind64 (Elf64_Sym *sym, unsigned int ndx, uintptr_t *refcook,
	      uintptr_t *defcook, unsigned int *flags, const char *symname)
{
  if (strcmp (symname, "audit30_func1") != 0)
    return sym->st_value;

  /* While _dl_runtime_resolve is still on the stack, unwind the current
     stack: the walk must cross the resolver trampoline and reach libc's
     startup frame (__libc_start_call_main).  A broken trampoline CFI
     (BZ #35074) shifts the frame boundary so that the walk stops early
     or produces duplicated frames; either condition fails the test.  */
  void *bt[32];
  int nframes = backtrace (bt, 32);
  char **names = backtrace_symbols (bt, nframes);
  int reached_libc = 0;
  int duplicated = 0;
  for (int i = 1; i < nframes; i++)
    {
      if (bt[i] == bt[i - 1])
	duplicated = 1;
      if (names != NULL && names[i] != NULL
	  && strstr (names[i], "libc.so.6(") != NULL)
	reached_libc = 1;
    }
  fprintf (stderr,
	   "tst-auditmod30: la_symbind64 '%s': %d frames, libc startup %s\n",
	   symname, nframes, reached_libc ? "reached" : "NOT reached");
  if (duplicated)
    fprintf (stderr, "tst-auditmod30: duplicated frames detected\n");
  free (names);
  if (duplicated || !reached_libc)
    {
      fprintf (stderr, "error: broken trampoline CFI\n");
      abort ();
    }
  return sym->st_value;
}
