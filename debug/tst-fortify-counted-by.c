/* Verify _FORTIFY_SOURCE=3 catches overflows on counted_by pointer members.
   Copyright The GNU Toolchain Authors.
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
#include <signal.h>
#include <stdbool.h>
#include <string.h>
#include <strings.h>
#include <wchar.h>

#include <support/capture_subprocess.h>
#include <support/check.h>
#include <support/next_to_fault.h>
#include <support/xstdio.h>

#if !defined __USE_FORTIFY_LEVEL || __USE_FORTIFY_LEVEL < 3
# define UNSUPPORTED_REASON "_FORTIFY_SOURCE=3 is not enabled"
#elif !__glibc_has_attribute (counted_by)
# define UNSUPPORTED_REASON \
  "compiler does not support __attribute__ ((counted_by))"
#elif defined __clang__ && !__glibc_clang_prereq (21, 0)
# define UNSUPPORTED_REASON \
  "Clang 21+ is required for counted_by on pointer members"
#elif !defined __clang__ && !__GNUC_PREREQ (16, 0)
# define UNSUPPORTED_REASON \
  "GCC 16+ is required for counted_by on pointer members"
#endif

#ifndef UNSUPPORTED_REASON

enum { BUF_LEN = 16, FILL_BYTE = 0xcc };

/* Kept volatile so the compiler cannot fold s->n to a constant at build
   time, ensuring the test exercises the runtime size check.  */
static volatile size_t buf_len = BUF_LEN;

/* Sized to BUF_LEN + 1 so overflow calls only overrun the destination.  */
static char src_char[BUF_LEN + 1];
static wchar_t src_wchar[BUF_LEN + 1];

struct char_buf
{
  size_t n;
  char *d __attribute__ ((counted_by (n)));
};

struct wchar_buf
{
  size_t n;
  wchar_t *d __attribute__ ((counted_by (n)));
};

/* Use a volatile pointer so the compiler keeps the loop instead of
   turning it into a memset call.  */
static void
poison_buffer (char *buf, size_t nbytes)
{
  volatile unsigned char *p = (volatile unsigned char *) buf;
  for (size_t i = 0; i < nbytes; i++)
    p[i] = FILL_BYTE;
}

# define DEFINE_CHAR_TEST(name, call_expr, expected)			\
  static __attribute__ ((noinline)) void				\
  call_##name (struct char_buf *s, size_t len)				\
  {									\
    call_expr;								\
  }									\
  static void								\
  child_##name (void *closure)						\
  {									\
    size_t n = buf_len;							\
    size_t len = *(const size_t *) closure;				\
    struct support_next_to_fault ntf					\
      = support_next_to_fault_allocate (n);				\
    poison_buffer (ntf.buffer, n);					\
    struct char_buf s = { .n = n, .d = ntf.buffer };			\
    call_##name (&s, len);						\
    for (size_t i = 0; i < n; i++)					\
      TEST_COMPARE ((unsigned char) s.d[i],				\
		    (unsigned char) (expected));			\
    support_next_to_fault_free (&ntf);					\
  }

# define DEFINE_WCHAR_TEST(name, call_expr, expected)			\
  static __attribute__ ((noinline)) void				\
  call_##name (struct wchar_buf *s, size_t len)				\
  {									\
    call_expr;								\
  }									\
  static void								\
  child_##name (void *closure)						\
  {									\
    size_t n = buf_len;							\
    size_t len = *(const size_t *) closure;				\
    size_t nbytes = n * sizeof (wchar_t);				\
    struct support_next_to_fault ntf					\
      = support_next_to_fault_allocate (nbytes);			\
    poison_buffer (ntf.buffer, nbytes);					\
    struct wchar_buf s							\
      = { .n = n, .d = (wchar_t *) (void *) ntf.buffer };		\
    call_##name (&s, len);						\
    for (size_t i = 0; i < n; i++)					\
      TEST_COMPARE (s.d[i], (wchar_t) (expected));			\
    support_next_to_fault_free (&ntf);					\
  }

DEFINE_CHAR_TEST (memcpy, memcpy (s->d, src_char, len), 'a')
DEFINE_CHAR_TEST (memmove, memmove (s->d, src_char, len), 'a')
DEFINE_CHAR_TEST (memset, memset (s->d, 0x5a, len), 0x5a)
DEFINE_CHAR_TEST (explicit_bzero, explicit_bzero (s->d, len), 0)
DEFINE_CHAR_TEST (memset_explicit, memset_explicit (s->d, 0x5a, len), 0x5a)
DEFINE_CHAR_TEST (bcopy, bcopy (src_char, s->d, len), 'a')
DEFINE_CHAR_TEST (bzero, bzero (s->d, len), 0)

static __attribute__ ((noinline)) void
call_mempcpy (struct char_buf *s, size_t len)
{
  char *end = mempcpy (s->d, src_char, len);
  if (len == s->n)
    TEST_VERIFY (end == s->d + len);
}

static void
child_mempcpy (void *closure)
{
  size_t n = buf_len;
  size_t len = *(const size_t *) closure;
  struct support_next_to_fault ntf = support_next_to_fault_allocate (n);

  poison_buffer (ntf.buffer, n);
  struct char_buf s = { .n = n, .d = ntf.buffer };
  call_mempcpy (&s, len);
  for (size_t i = 0; i < n; i++)
    TEST_COMPARE ((unsigned char) s.d[i], (unsigned char) 'a');
  support_next_to_fault_free (&ntf);
}

static __attribute__ ((noinline)) void
call_fread (struct char_buf *s, size_t len, FILE *fp)
{
  size_t nread = fread (s->d, 1, len, fp);
  TEST_COMPARE (nread, len);
}

static void
child_fread (void *closure)
{
  size_t n = buf_len;
  size_t len = *(const size_t *) closure;
  struct support_next_to_fault ntf = support_next_to_fault_allocate (n);

  poison_buffer (ntf.buffer, n);
  struct char_buf s = { .n = n, .d = ntf.buffer };
  FILE *fp = xfopen ("/dev/zero", "r");
  call_fread (&s, len, fp);
  for (size_t i = 0; i < n; i++)
    TEST_COMPARE ((unsigned char) s.d[i], (unsigned char) 0);
  xfclose (fp);
  support_next_to_fault_free (&ntf);
}

DEFINE_WCHAR_TEST (wmemcpy, wmemcpy (s->d, src_wchar, len), L'a')
DEFINE_WCHAR_TEST (wmemmove, wmemmove (s->d, src_wchar, len), L'a')
DEFINE_WCHAR_TEST (wmemset, wmemset (s->d, L'x', len), L'x')

static __attribute__ ((noinline)) void
call_wmempcpy (struct wchar_buf *s, size_t len)
{
  wchar_t *end = wmempcpy (s->d, src_wchar, len);
  if (len == s->n)
    TEST_VERIFY (end == s->d + len);
}

static void
child_wmempcpy (void *closure)
{
  size_t n = buf_len;
  size_t len = *(const size_t *) closure;
  size_t nbytes = n * sizeof (wchar_t);
  struct support_next_to_fault ntf = support_next_to_fault_allocate (nbytes);

  poison_buffer (ntf.buffer, nbytes);
  struct wchar_buf s = { .n = n, .d = (wchar_t *) (void *) ntf.buffer };
  call_wmempcpy (&s, len);
  for (size_t i = 0; i < n; i++)
    TEST_COMPARE (s.d[i], (wchar_t) L'a');
  support_next_to_fault_free (&ntf);
}

static void
run_case (void (*fn) (void *), size_t len, const char *label,
	  bool expect_abort)
{
  struct support_capture_subprocess proc
    = support_capture_subprocess (fn, &len);

  if (expect_abort)
    {
      support_capture_subprocess_check (&proc, label, -SIGABRT,
					sc_allow_stderr);
      TEST_VERIFY (strstr (proc.err.buffer, "buffer overflow detected")
		   != NULL);
    }
  else
    support_capture_subprocess_check (&proc, label, 0, sc_allow_none);

  support_capture_subprocess_free (&proc);
}

# define RUN_TEST(name)							\
  do									\
    {									\
      run_case (child_##name, fit, #name " (fit)", false);		\
      run_case (child_##name, overflow, #name " (overflow)", true);	\
    }									\
  while (0)

static int
do_test (void)
{
  size_t fit = buf_len;
  size_t overflow = buf_len + 1;

  memset (src_char, 'a', sizeof (src_char));
  wmemset (src_wchar, L'a', array_length (src_wchar));

  RUN_TEST (memcpy);
  RUN_TEST (memmove);
  RUN_TEST (mempcpy);
  RUN_TEST (memset);
  RUN_TEST (explicit_bzero);
  RUN_TEST (memset_explicit);
  RUN_TEST (bcopy);
  RUN_TEST (bzero);
  RUN_TEST (fread);

  RUN_TEST (wmemcpy);
  RUN_TEST (wmemmove);
  RUN_TEST (wmempcpy);
  RUN_TEST (wmemset);

  return 0;
}

#else

static int
do_test (void)
{
  FAIL_UNSUPPORTED ("%s", UNSUPPORTED_REASON);
}

#endif

#include <support/test-driver.c>
