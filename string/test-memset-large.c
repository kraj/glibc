/* Test memset with large sizes.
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

#define TEST_MAIN
#define TEST_NAME "memset"
#define START_SIZE 0x100000   /* 1 MiB */
#define MAX_SIZE   0x1000000  /* 16 MiB */
/* Room for the alignment and for the bytes checked around the buffer.  */
#define MIN_PAGE_SIZE (MAX_SIZE + 0x20000)
#include "test-string.h"
#include <array_length.h>

typedef void *(*proto_t) (void *, int, size_t);

IMPL (memset, 1)

/* Number of bytes checked before and after the buffer.  It is larger than
   the block size of any cache clearing instruction.  */
#define GUARD_SIZE 4096

static void
test_cc_inhibit_loop_to_libcall
fill (unsigned char *s, unsigned char c, size_t n)
{
  for (size_t i = 0; i < n; i++)
    s[i] = c;
}

static void
check (impl_t *impl, const char *what, const unsigned char *s,
       unsigned char c, size_t n, size_t align, size_t len)
{
  unsigned char diff = 0;
  for (size_t i = 0; i < n; i++)
    diff |= s[i] ^ c;
  if (diff == 0)
    return;

  size_t first = 0;
  while (s[first] == c)
    first++;
  printf ("error: %s: wrong byte %s at offset %zu (align %zu, size %zu)\n",
	  impl->name, what, first, align, len);
  ret = 1;
}

static void
do_one_test (impl_t *impl, size_t align, int c, size_t len)
{
  unsigned char *start = buf1;
  unsigned char *s = start + GUARD_SIZE + align;
  unsigned char sentinel = ~c;

  fill (start, sentinel, GUARD_SIZE + align + len + GUARD_SIZE);

  if (CALL (impl, s, c, len) != s)
    {
      printf ("error: %s: wrong return value (align %zu, size %zu)\n",
	      impl->name, align, len);
      ret = 1;
    }

  check (impl, "before the buffer", start, sentinel, s - start, align, len);
  check (impl, "in the buffer", s, c, len, align, len);
  check (impl, "after the buffer", s + len, sentinel, GUARD_SIZE, align, len);
}

static void
do_test (size_t align, int c, size_t len)
{
  FOR_EACH_IMPL (impl, 0)
    do_one_test (impl, align, c, len);
}

int
test_main (void)
{
  static const size_t aligns[] = { 0, 1, 64, 128, 255 };

  test_init ();

  printf ("%23s", "");
  FOR_EACH_IMPL (impl, 0)
    printf ("\t%s", impl->name);
  putchar ('\n');

  for (size_t len = START_SIZE; len <= MAX_SIZE; len *= 2)
    {
      for (size_t i = 0; i < array_length (aligns); i++)
	{
	  do_test (aligns[i], 0, len - 1);
	  do_test (aligns[i], 0, len);
	  do_test (aligns[i], 0, len + 1);
	}
      do_test (1, 0x5a, len);
    }

  return ret;
}

#include <support/test-driver.c>
