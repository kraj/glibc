/* Check combining base character state handling in the IBM1390 and
   IBM1399 encoders (bug 35036).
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

/* A combining base character that ends an input buffer is stored in
   the conversion state.  It combines with a suitable combining
   character in the next iconv call, is written out on its own before
   an unsuitable character, and is flushed by the state reset.  */

#include <errno.h>
#include <iconv.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <support/check.h>

/* Fills the whole output buffer (and a few bytes beyond the declared
   capacity) with a sentinel, to catch both writes past the buffer and
   writes that the return value does not account for.  */
static void
fill_sentinel (unsigned char *buf, size_t cap)
{
  memset (buf, 0x55, cap + 8);
}

static void
check_sentinel (const char *tag, const unsigned char *buf, size_t cap,
		size_t outlen)
{
  for (size_t i = outlen; i < cap + 8; i++)
    if (buf[i] != 0x55)
      FAIL_EXIT1 ("%s: wrote to the output buffer at offset %zu without "
		  "reporting it", tag, i);
}

struct result
{
  size_t ret;
  int err;
  size_t inleft;
  size_t outlen;
  unsigned char out[64];
};

static void
clear (struct result *r)
{
  memset (r, 0, sizeof (*r));
}

static void
check_conv (const char *tag, struct result *r, ssize_t ret, int err,
	    size_t inleft, const unsigned char *out, size_t outlen)
{
  if (r->ret != (size_t) ret || r->err != err || r->inleft != inleft
      || r->outlen != outlen || memcmp (r->out, out, outlen) != 0)
    {
      printf ("%s: unexpected conversion result\n", tag);
      TEST_COMPARE (r->ret, (size_t) ret);
      TEST_COMPARE (r->err, err);
      TEST_COMPARE (r->inleft, inleft);
      TEST_COMPARE (r->outlen, outlen);
      TEST_COMPARE_BLOB (r->out, r->outlen, out, outlen);
    }
}

/* One iconv call with WCHAR_T input built from wide characters.  */
static struct result
call_wide (iconv_t cd, const char *tag, const wchar_t *w, size_t n,
	   size_t outcap)
{
  unsigned char inbuf[64];
  TEST_VERIFY_EXIT (n * sizeof (wchar_t) <= sizeof (inbuf));
  memcpy (inbuf, w, n * sizeof (wchar_t));
  char *inp = (char *) inbuf;
  size_t inleft = n * sizeof (wchar_t);
  unsigned char outbuf[64];
  char *outp = (char *) outbuf;
  size_t outleft = outcap;
  struct result r;
  clear (&r);
  fill_sentinel (outbuf, outcap);
  errno = 0;
  r.ret = iconv (cd, &inp, &inleft, &outp, &outleft);
  r.err = errno;
  r.inleft = inleft;
  r.outlen = outcap - outleft;
  memcpy (r.out, outbuf, r.outlen);
  check_sentinel (tag, outbuf, outcap, r.outlen);
  return r;
}

/* One iconv call with raw input bytes (native byte order).  */
static struct result
call_raw (iconv_t cd, const char *tag, const void *bytes, size_t len,
	  size_t outcap)
{
  char *inp = (char *) bytes;
  size_t inleft = len;
  unsigned char outbuf[64];
  char *outp = (char *) outbuf;
  size_t outleft = outcap;
  struct result r;
  clear (&r);
  fill_sentinel (outbuf, outcap);
  errno = 0;
  r.ret = iconv (cd, &inp, &inleft, &outp, &outleft);
  r.err = errno;
  r.inleft = inleft;
  r.outlen = outcap - outleft;
  memcpy (r.out, outbuf, r.outlen);
  check_sentinel (tag, outbuf, outcap, r.outlen);
  return r;
}

static struct result
flush_cd (iconv_t cd, const char *tag, size_t outcap)
{
  unsigned char outbuf[64];
  char *outp = (char *) outbuf;
  size_t outleft = outcap;
  struct result r;
  clear (&r);
  fill_sentinel (outbuf, outcap);
  errno = 0;
  r.ret = iconv (cd, NULL, NULL, &outp, &outleft);
  r.err = errno;
  r.inleft = 0;
  r.outlen = outcap - outleft;
  memcpy (r.out, outbuf, r.outlen);
  check_sentinel (tag, outbuf, outcap, r.outlen);
  return r;
}

/* Code point bytes in native byte order.  */
static void
cp_bytes (uint32_t cp, unsigned char b[4])
{
  memcpy (b, &cp, 4);
}

static void
test_pending (const char *coding, unsigned char a_byte)
{
  /* A lone combining base character is consumed with no output and
     kept in the state.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "lone base", L"\u00e6", 1, 16);
    check_conv ("lone base: consumed, no output", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    /* The flush writes SO, the base character, and SI.  */
    r = flush_cd (cd, "flush (sb)", 16);
    check_conv ("flush after lone base (sb)", &r, 0, 0, 0,
		(const unsigned char *) "\x0e\xd6\x7b\x0f", 4);
    /* A second flush produces nothing.  */
    r = flush_cd (cd, "second flush", 16);
    check_conv ("second flush", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* A combining character in the next call combines with the stored
     base character.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "cross-call first", L"\u00e6", 1, 16);
    check_conv ("cross-call: first call", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    r = call_wide (cd, "cross-call second", L"\u0300", 1, 16);
    check_conv ("cross-call: combines", &r, 0, 0, 0,
		(const unsigned char *) "\x0e\xec\xc3", 3);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* A complete pair in one buffer is not deferred: with minimal
     output capacity, only SO is written and nothing is consumed.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "same-buffer cap 1",
				 L"\u00e6\u0300", 2, 1);
    check_conv ("same-buffer, cap 1: E2BIG, only SO, nothing consumed",
		&r, -1, E2BIG, 8, (const unsigned char *) "\x0e", 1);
    /* Resending the complete pair on the same descriptor does not
       write another SO.  */
    r = call_wide (cd, "same-buffer retry", L"\u00e6\u0300", 2, 2);
    check_conv ("same-buffer retry: no repeated SO", &r, 0, 0, 0,
		(const unsigned char *) "\xec\xc3", 2);
    TEST_COMPARE (iconv_close (cd), 0);
  }
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "same-buffer one call",
				 L"\u00e6\u0300", 2, 4);
    check_conv ("same-buffer one call", &r, 0, 0, 0,
		(const unsigned char *) "\x0e\xec\xc3", 3);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* The pending base character is written out before an ordinary
     single-byte character.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "pending ordinary setup",
				 L"\u00e6", 1, 16);
    check_conv ("pending + ordinary: setup", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    unsigned char expect[] = { 0x0e, 0xd6, 0x7b, 0x0f, a_byte };
    r = call_wide (cd, "pending ordinary", L"a", 1, 16);
    check_conv ("pending + ordinary: base then SI then 'a'", &r, 0, 0, 0,
		expect, 5);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* The pending base character is written out before another base
     character, which is itself stored in the state.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "two bases setup", L"\u00e6", 1, 16);
    check_conv ("two bases: setup", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    r = call_wide (cd, "two bases second", L"\u304b", 1, 16);
    check_conv ("two bases: first written, second pending", &r, 0, 0, 0,
		(const unsigned char *) "\x0e\xd6\x7b", 3);
    r = flush_cd (cd, "two bases flush", 16);
    check_conv ("two bases: flush second (db)", &r, 0, 0, 0,
		(const unsigned char *) "\x44\x86\x0f", 3);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* A combining character without standalone mapping after a pending
     base character: the base character is written out, then the
     error is reported without consuming anything.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "EILSEQ setup", L"\u00e6", 1, 16);
    check_conv ("EILSEQ: setup", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    r = call_wide (cd, "EILSEQ mark", L"\u309a", 1, 16);
    check_conv ("EILSEQ: pending out, then error, nothing consumed",
		&r, -1, EILSEQ, 4,
		(const unsigned char *) "\x0e\xd6\x7b", 3);
    /* Conversion continues normally after the error.  */
    unsigned char expect[] = { 0x0f, a_byte };
    r = call_wide (cd, "EILSEQ continue", L"a", 1, 16);
    check_conv ("EILSEQ: continues without repeating the base", &r, 0,
		0, 0, expect, 2);
    r = flush_cd (cd, "EILSEQ final flush", 16);
    check_conv ("EILSEQ: final flush is empty", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    TEST_COMPARE (iconv_close (cd), 0);
  }
  /* Contrast: a matching mark combines.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "combine setup", L"\u304b", 1, 16);
    check_conv ("combine contrast: setup", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    r = call_wide (cd, "combine mark", L"\u309a", 1, 16);
    check_conv ("combine contrast: combines", &r, 0, 0, 0,
		(const unsigned char *) "\x0e\xec\xb5", 3);
    TEST_COMPARE (iconv_close (cd), 0);
  }
  /* Contrast: an unmatched mark with a standalone mapping.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "unmatched setup", L"\u304b", 1, 16);
    check_conv ("unmatched mark: setup", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    r = call_wide (cd, "unmatched mark", L"\u0300", 1, 16);
    check_conv ("unmatched mark: base, then mark mapping", &r, 0, 0, 0,
		(const unsigned char *) "\x0e\x44\x86\xea\x51", 5);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* An illegal code point after a pending base character: the base
     character is written out before the error is reported.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "illegal setup", L"\u00e6", 1, 16);
    check_conv ("illegal: setup", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    unsigned char bad[4];
    cp_bytes (UINT32_MAX, bad);
    r = call_raw (cd, "illegal code point", bad, 4, 16);
    check_conv ("illegal: pending out, then EILSEQ", &r, -1, EILSEQ, 4,
		(const unsigned char *) "\x0e\xd6\x7b", 3);
    unsigned char expect[] = { 0x0f, a_byte };
    r = call_wide (cd, "illegal continue", L"a", 1, 16);
    check_conv ("illegal: continues without repeating the base", &r, 0,
		0, 0, expect, 2);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* A trailing fragment of the combining character leaves only the
     fragment unconsumed; resending the complete code point combines
     it with the stored base character.  */
  for (int k = 1; k <= 3; k++)
    {
      iconv_t cd = iconv_open (coding, "WCHAR_T");
      TEST_VERIFY_EXIT (cd != (iconv_t) -1);
      unsigned char mark[4];
      cp_bytes (0x300, mark);
      unsigned char inbuf[8];
      cp_bytes (0xe6, inbuf);
      memcpy (inbuf + 4, mark, k);
      struct result r = call_raw (cd, "fragment", inbuf, 4 + k, 16);
      char tag[64];
      snprintf (tag, sizeof tag, "fragment k=%d: EINVAL, only base consumed",
		k);
      check_conv (tag, &r, -1, EINVAL, k, (const unsigned char *) "", 0);
      /* Resend the complete code point (the retained fragment plus
	 the remaining bytes).  */
      memcpy (inbuf + 4, mark, 4);
      r = call_raw (cd, "fragment completion", inbuf + 4, 4, 16);
      snprintf (tag, sizeof tag, "fragment k=%d: completion combines", k);
      check_conv (tag, &r, 0, 0, 0,
		  (const unsigned char *) "\x0e\xec\xc3", 3);
      TEST_COMPARE (iconv_close (cd), 0);
    }

  /* Flush capacity scan with the sb bit set: insufficient capacity
     leaves the state unchanged.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "flush scan setup", L"\u00e6", 1, 16);
    check_conv ("flush scan: setup", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    for (size_t cap = 0; cap < 4; cap++)
      {
	r = flush_cd (cd, "flush scan", cap);
	char tag[64];
	snprintf (tag, sizeof tag, "flush scan cap=%zu: E2BIG, no output",
		  cap);
	check_conv (tag, &r, -1, E2BIG, 0, (const unsigned char *) "", 0);
      }
    r = flush_cd (cd, "flush scan exact", 4);
    check_conv ("flush scan cap=4: exact output", &r, 0, 0, 0,
		(const unsigned char *) "\x0e\xd6\x7b\x0f", 4);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* Flush capacity scan with the db bit set.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "db flush setup", L"\u00e6\u0300", 2, 16);
    check_conv ("db flush: establishes db mode", &r, 0, 0, 0,
		(const unsigned char *) "\x0e\xec\xc3", 3);
    r = call_wide (cd, "db flush pending", L"\u00e6", 1, 16);
    check_conv ("db flush: pending base, no output", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    for (size_t cap = 0; cap < 3; cap++)
      {
	r = flush_cd (cd, "db flush scan", cap);
	char tag[64];
	snprintf (tag, sizeof tag, "db flush scan cap=%zu", cap);
	check_conv (tag, &r, -1, E2BIG, 0, (const unsigned char *) "", 0);
      }
    r = flush_cd (cd, "db flush exact", 3);
    check_conv ("db flush cap=3: no SO needed", &r, 0, 0, 0,
		(const unsigned char *) "\xd6\x7b\x0f", 3);
    r = flush_cd (cd, "db flush again", 16);
    check_conv ("db flush: second flush is empty", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* Combination cut short after SO: nothing is consumed and the
     retry does not write another SO.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "combine cap setup", L"\u00e6", 1, 16);
    check_conv ("combine cap: setup", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    r = call_wide (cd, "combine cap 1", L"\u0300", 1, 1);
    check_conv ("combine cap 1: SO only, E2BIG, mark unconsumed",
		&r, -1, E2BIG, 4, (const unsigned char *) "\x0e", 1);
    r = call_wide (cd, "combine cap retry", L"\u0300", 1, 2);
    check_conv ("combine cap retry: combines without repeated SO",
		&r, 0, 0, 0, (const unsigned char *) "\xec\xc3", 2);
    TEST_COMPARE (iconv_close (cd), 0);
  }
  /* The pending base character's own output cut short after SO:
     the retry does not write another SO.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "base cap setup", L"\u304b", 1, 16);
    check_conv ("base cap: setup", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    r = call_wide (cd, "base cap 1", L"a", 1, 1);
    check_conv ("base cap 1: SO only, E2BIG, 'a' unconsumed",
		&r, -1, E2BIG, 4, (const unsigned char *) "\x0e", 1);
    unsigned char expect[] = { 0x44, 0x86, 0x0f, a_byte };
    r = call_wide (cd, "base cap retry", L"a", 1, 16);
    check_conv ("base cap retry: base then 'a', no repeated SO",
		&r, 0, 0, 0, expect, 4);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* The discarding reset must not leak the pending character into
     the next stream.  */
  {
    iconv_t cd = iconv_open (coding, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "reset setup", L"\u00e6", 1, 16);
    check_conv ("reset: setup", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    TEST_COMPARE (iconv (cd, NULL, NULL, NULL, NULL), 0);
    unsigned char expect[] = { a_byte };
    r = call_wide (cd, "reset reuse", L"a", 1, 16);
    check_conv ("reset: no pending leak, fresh state", &r, 0, 0, 0,
		expect, 1);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* Multi-step chain: the base character is deferred across
     iconv calls and flushed at the end.  */
  {
    iconv_t cd = iconv_open (coding, "UTF-8");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_raw (cd, "chain base", "\xc3\xa6", 2, 16);
    check_conv ("chain: base deferred", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    r = call_raw (cd, "chain mark", "\xcc\x80", 2, 16);
    check_conv ("chain: mark combines", &r, 0, 0, 0,
		(const unsigned char *) "\x0e\xec\xc3", 3);
    r = flush_cd (cd, "chain flush", 16);
    check_conv ("chain: flush switches back", &r, 0, 0, 0,
		(const unsigned char *) "\x0f", 1);
    TEST_COMPARE (iconv_close (cd), 0);
  }
  /* Multi-step chain with a lone base character: the flush writes
     it out.  */
  {
    iconv_t cd = iconv_open (coding, "UTF-8");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_raw (cd, "chain lone base", "\xc3\xa6", 2, 16);
    check_conv ("chain lone base: deferred", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    r = flush_cd (cd, "chain lone flush", 16);
    check_conv ("chain lone base: flush writes it out", &r, 0, 0, 0,
		(const unsigned char *) "\x0e\xd6\x7b\x0f", 4);
    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* With //IGNORE, an illegal character after a pending base
     character is skipped.  */
  {
    char name[32];
    snprintf (name, sizeof name, "%s//IGNORE", coding);
    iconv_t cd = iconv_open (name, "WCHAR_T");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);
    struct result r = call_wide (cd, "ignore setup", L"\u00e6", 1, 16);
    check_conv ("ignore: setup", &r, 0, 0, 0,
		(const unsigned char *) "", 0);
    unsigned char bad[4];
    cp_bytes (UINT32_MAX, bad);
    r = call_raw (cd, "ignore illegal", bad, 4, 16);
    check_conv ("ignore: pending out, illegal skipped", &r, 1, 0, 0,
		(const unsigned char *) "\x0e\xd6\x7b", 3);
    TEST_COMPARE (iconv_close (cd), 0);
  }
}

static int
do_test (void)
{
  test_pending ("IBM1390", 0x62);
  test_pending ("IBM1399", 0x81);
  return 0;
}

#include <support/test-driver.c>
