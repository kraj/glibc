/* Test regexec regs with injected allocation failures (bug 35136).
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

/* This test invokes regexec failing one memory allocation in each
   call.  We test that neither of the pointers in the "regs" structure
   after the call, was one of the pointers freed due to the failed
   alloc.  */

#include <errno.h>
#include <regex.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include <support/check.h>
#include <support/support.h>
#include <support/xdlfcn.h>

static void *(*real_malloc) (size_t);
static void *(*real_realloc) (void *, size_t);
static void (*real_free) (void *);

/* This must be a constructor in case malloc et al are called before
   main.  */
static void __attribute__ ((constructor))
resolve_allocator (void)
{
  real_malloc = xdlsym (RTLD_NEXT, "malloc");
  real_realloc = xdlsym (RTLD_NEXT, "realloc");
  real_free = xdlsym (RTLD_NEXT, "free");
}

/* Number of malloc/realloc calls we've made.  */
static int alloc_count = 1;
/* Which call to artificially fail.  */
static int alloc_to_fail = -1;

static struct free_list_t {
  struct free_list_t *next;
} *free_list = NULL;

static int
fail_this_allocation (void)
{
  unsigned int count = alloc_count;
  alloc_count = count + 1;
  return count == alloc_to_fail;
}

static void
set_to_fail (unsigned int which)
{
  alloc_to_fail = which;
  alloc_count = 0;

  /* To speed up the test, only record chunks that were freed during
     this iteration.  */
  free_list = NULL;
}

static void
set_no_fails (void)
{
  alloc_to_fail = -1;
  alloc_count = 1;
}

void *
malloc (size_t size)
{
  if (fail_this_allocation ())
    {
      errno = ENOMEM;
      return NULL;
    }
  void *p = real_malloc (size);
  return p;
}

void *
realloc (void *ptr, size_t size)
{
  if (fail_this_allocation ())
    {
      errno = ENOMEM;
      return NULL;
    }

  /* Always do malloc/copy/free so that all pointers are unique.  */
  void *p = real_malloc (size);
  if (p == NULL)
    return p;
  size_t old_sz = malloc_usable_size (ptr);
  memcpy (p, ptr, (size < old_sz) ? size : old_sz);
  /* This is the fake free, below.  */
  free (ptr);
  return p;
}

static bool
was_freed (void *ptr)
{
  struct free_list_t *fp = free_list;
  while (fp != NULL)
    {
      if (fp == ptr)
	return true;
      fp = fp->next;
    }
  return false;
}

void
free (void *ptr)
{
  if (ptr == NULL)
    return;

  /* This is the core of the test - if a double free is detected while
     we're running the test, fail.  Do not fail for double free
     outside the test code.  */
  if (was_freed (ptr) && alloc_to_fail >= 0)
    {
      FAIL ("double free detected");
      return;
    }

  /* Don't actually free it, just add it to the list, so we know every
     allocation gives a unique pointer.  */
  struct free_list_t *fp = (struct free_list_t *)ptr;
  fp->next = free_list;
  free_list = fp;
}

static int
do_test (void)
{
  struct re_pattern_buffer pattern = {0};
  struct re_registers regs = {0};
  char expr[] = "(a)(b)(c)";
  char input[] = "_abc_";

  re_set_syntax (RE_SYNTAX_POSIX_EXTENDED);
  const char *error = re_compile_pattern (expr, strlen (expr), &pattern);
  TEST_VERIFY (error == NULL);

  int which_fails;

  /* There are about 13 allocations in re_search.  */

  /* This loop tests the realloc case in re_copy_regs.  */
  for (which_fails = 2; which_fails < 20; which_fails ++)
    {
      set_to_fail (which_fails);
      /* We allocate these buffers here, and free them after.  The
	 bug caused one of these to be freed after a failed
	 realloc, but not removed from the regs structure.  */
      regoff_t *start = xmalloc (sizeof (regoff_t));
      regoff_t *end = xmalloc (sizeof (regoff_t));
      /* The pattern needs >=4 regs, but we're giving it 1, so a
	 realloc will be required.  */
      re_set_registers (&pattern, &regs, 1, start, end);

      /* We don't care if this succeeds or not (it won't).  We only
	 care if a double free happens below.  */
      re_search (&pattern, input, strlen (input),
		 0, strlen (input), &regs);

      /* The test fails if one of these frees causes a double
	 free.  */
      free (regs.start);
      free (regs.end);
      set_no_fails ();
    }

  /* This loop tests the malloc case.  */
  for (which_fails = 0; which_fails < 20; which_fails ++)
    {
      set_to_fail (which_fails);
      re_set_registers (&pattern, &regs, 0, NULL, NULL);

      re_search (&pattern, input, strlen (input),
		 0, strlen (input), &regs);

      free (regs.start);
      free (regs.end);
      set_no_fails ();
    }

  return 0;
}

#include <support/test-driver.c>
