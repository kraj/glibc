/* Verify ISO-2022-CN-EXT does not write out of the bounds.
   Copyright (C) 2024-2026 Free Software Foundation, Inc.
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

#include <stdio.h>
#include <string.h>

#include <errno.h>
#include <iconv.h>
#include <sys/mman.h>

#include <support/xunistd.h>
#include <support/check.h>
#include <support/next_to_fault.h>
#include <support/support.h>

/* The test sets up a two memory page buffer with the second page marked
   PROT_NONE to trigger a fault if the conversion writes beyond the exact
   expected amount.  Then we carry out various conversions and precisely
   place the start of the output buffer in order to trigger a SIGSEGV if the
   process writes anywhere between 1 and page sized bytes more (only one
   PROT_NONE page is setup as a canary) than expected.  These tests exercise
   all three of the cases in ISO-2022-CN-EXT where the converter must switch
   character sets and may run out of buffer space while doing the
   operation.  */

/* FROM-direction regression tests for bug 34774: a lone SO (0x0e)
   without any announced SO designation.  The error paths must leave
   the input pointer on the offending SO byte, and //IGNORE must skip
   it exactly once.  */

static void
test_lone_so_plain (void)
{
  iconv_t cd = iconv_open ("UTF-8", "ISO-2022-CN-EXT");
  TEST_VERIFY_EXIT (cd != (iconv_t) -1);
  char in[] = { 0x0e };
  char out[8];
  char *ip = in, *op = out;
  size_t il = sizeof in, ol = sizeof out;
  errno = 0;
  TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) -1);
  TEST_COMPARE (errno, EILSEQ);
  TEST_VERIFY (ip == in);
  TEST_COMPARE (il, (size_t) 1);
  TEST_COMPARE (iconv_close (cd), 0);
}

static void
test_so_after_ascii (void)
{
  iconv_t cd = iconv_open ("UTF-8", "ISO-2022-CN-EXT");
  TEST_VERIFY_EXIT (cd != (iconv_t) -1);
  char in[] = { 'A', 0x0e, 'B' };
  char out[8];
  char *ip = in, *op = out;
  size_t il = sizeof in, ol = sizeof out;
  errno = 0;
  TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) -1);
  TEST_COMPARE (errno, EILSEQ);
  TEST_VERIFY (ip == in + 1);
  TEST_COMPARE (il, (size_t) 2);
  TEST_VERIFY (op == out + 1);
  TEST_COMPARE_BLOB (out, op - out, "A", 1);
  TEST_COMPARE (iconv_close (cd), 0);
}

static void
test_lone_so_ignore (void)
{
  iconv_t cd = iconv_open ("UTF-8//IGNORE", "ISO-2022-CN-EXT");
  TEST_VERIFY_EXIT (cd != (iconv_t) -1);
  char in[] = { 0x0e, 'A', 'B' };
  char out[8];
  char *ip = in, *op = out;
  size_t il = sizeof in, ol = sizeof out;
  errno = 0;
  /* With //IGNORE the offending SO must be skipped exactly once and the
     following ASCII must be converted.  Note that glibc still reports
     EILSEQ here: the ignore arm of STANDARD_FROM_LOOP_ERR_HANDLER does
     not reset result, which stays __GCONV_ILLEGAL_INPUT, and the
     iconv() wrapper maps that status to -1 plus EILSEQ
     unconditionally (iconv/iconv.c).  */
  TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) -1);
  TEST_COMPARE (errno, EILSEQ);
  TEST_VERIFY (ip == in + 3);
  TEST_COMPARE (il, (size_t) 0);
  TEST_COMPARE_BLOB (out, op - out, "AB", 2);
  TEST_COMPARE (iconv_close (cd), 0);
}

static void
test_caller_skip_no_underflow (void)
{
  /* A caller that skips the offending byte on EILSEQ and calls
     iconv() again.  With the fix, the first call reports the SO as
     unconsumed input, so the skip drops the SO itself and the rest of
     the input still converts.  */
  iconv_t cd = iconv_open ("UTF-8", "ISO-2022-CN-EXT");
  TEST_VERIFY_EXIT (cd != (iconv_t) -1);
  char in[] = { 0x0e, 'A' };
  char out[8];
  char *ip = in, *op = out;
  size_t il = sizeof in, ol = sizeof out;
  errno = 0;
  TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) -1);
  TEST_COMPARE (errno, EILSEQ);
  /* The SO is the offending byte and must still be unconsumed; do not
     run the caller-side skip unless this precondition holds, or the
     test itself would advance past the end of the input.  */
  TEST_VERIFY_EXIT (ip == in);
  TEST_VERIFY_EXIT (il == 2);
  ++ip;
  --il;
  op = out;
  ol = sizeof out;
  errno = 0;
  TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) 0);
  TEST_COMPARE (il, (size_t) 0);
  TEST_COMPARE ((size_t) (op - out), (size_t) 1);
  TEST_COMPARE_BLOB (out, op - out, "A", 1);
  TEST_COMPARE (iconv_close (cd), 0);
}

static void
test_lone_so_tail_caller_skip (void)
{
  /* A lone SO at the end of the input.  Before the fix the first call
     consumed the SO and left the remaining length at 0, so a caller
     skipping the offending byte decremented that length to
     (size_t) -1.  */
  iconv_t cd = iconv_open ("UTF-8", "ISO-2022-CN-EXT");
  TEST_VERIFY_EXIT (cd != (iconv_t) -1);
  char in[] = { 'A', 0x0e };
  char out[8];
  char *ip = in, *op = out;
  size_t il = sizeof in, ol = sizeof out;
  errno = 0;
  TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) -1);
  TEST_COMPARE (errno, EILSEQ);
  TEST_VERIFY_EXIT (ip == in + 1);
  TEST_VERIFY_EXIT (il == 1);
  ++ip;
  --il;
  op = out;
  ol = sizeof out;
  errno = 0;
  TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) 0);
  TEST_COMPARE (il, (size_t) 0);
  TEST_COMPARE (iconv_close (cd), 0);
}

static void
test_designated_so (void)
{
  /* Positive case: with an announced designation the SO switches to
     the designated set, consumes exactly one byte, and the following
     7-bit GB2312 pair converts.  ESC $ ) A designates GB2312;
     0x52 0x3b is the 7-bit form of the GB2312 code for U+4E00.  */
  iconv_t cd = iconv_open ("UTF-8", "ISO-2022-CN-EXT");
  TEST_VERIFY_EXIT (cd != (iconv_t) -1);
  char in[] = { 0x1b, '$', ')', 'A', 0x0e, 0x52, 0x3b, 0x0f, 'Z' };
  char out[16];
  char *ip = in, *op = out;
  size_t il = sizeof in, ol = sizeof out;
  errno = 0;
  TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) 0);
  TEST_COMPARE (il, (size_t) 0);
  TEST_COMPARE ((size_t) (op - out), (size_t) 4);
  TEST_COMPARE_BLOB (out, 4, "\xe4\xb8\x80Z", 4);
  TEST_COMPARE (iconv_close (cd), 0);
}

static void
test_trailing_so_ignore (void)
{
  /* The shape from bug 34774: a lone SO as the last input byte with
     //IGNORE.  Place the input right before an inaccessible page so
     that a read past the end faults.  */
  struct support_next_to_fault ntf = support_next_to_fault_allocate (2);
  ntf.buffer[0] = 'A';
  ntf.buffer[1] = 0x0e;
  iconv_t cd = iconv_open ("UTF-8//IGNORE", "ISO-2022-CN-EXT");
  TEST_VERIFY_EXIT (cd != (iconv_t) -1);
  char out[8];
  char *ip = ntf.buffer, *op = out;
  size_t il = 2, ol = sizeof out;
  errno = 0;
  TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) -1);
  TEST_COMPARE (errno, EILSEQ);
  TEST_VERIFY (ip == ntf.buffer + 2);
  TEST_COMPARE (il, (size_t) 0);
  TEST_COMPARE_BLOB (out, op - out, "A", 1);
  TEST_COMPARE (iconv_close (cd), 0);
  support_next_to_fault_free (&ntf);
}

/* FROM-direction regression tests for the SS2 (ESC N) error position:
   on an invalid CNS 11643 plane 2 payload the non-ignore error path
   must leave the input pointer on the ESC byte (not two bytes past
   it), and //IGNORE must skip the whole four-byte SS2 sequence from
   the ESC.  */

/* Common runner: convert in/n with tocode, verify ret/errno, where the
   input pointer stops, and the produced output bytes.  */
static void
run_ss2 (const char *tocode, const char *in, size_t n,
	 size_t exp_consumed, const char *exp_out, size_t exp_outlen,
	 int exp_eilseq)
{
  iconv_t cd = iconv_open (tocode, "ISO-2022-CN-EXT");
  TEST_VERIFY_EXIT (cd != (iconv_t) -1);
  char out[16];
  char *ip = (char *) in, *op = out;
  size_t il = n, ol = sizeof out;
  errno = 0;
  if (exp_eilseq)
    {
      TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) -1);
      TEST_COMPARE (errno, EILSEQ);
    }
  else
    TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) 0);
  TEST_COMPARE ((size_t) (ip - in), exp_consumed);
  TEST_COMPARE (il, n - exp_consumed);
  TEST_COMPARE ((size_t) (op - out), exp_outlen);
  TEST_COMPARE_BLOB (out, op - out, exp_out, exp_outlen);
  TEST_COMPARE (iconv_close (cd), 0);
}

/* Plane-2 designation ESC $ * H followed by an SS2 sequence.  */
static const char ss2_desig[] = { 0x1b, '$', '*', 'H' };

static void
test_ss2_invalid_payload_minimal (void)
{
  /* An invalid SS2 payload without a prior designation, after ASCII
     output: the error position is still the ESC.  */
  char in[] = { 'A', 0x1b, 0x4e, 0x7f, 0x7f, 'B' };
  run_ss2 ("UTF-8", in, sizeof in, 1, "A", 1, 1);
}

static void
test_ss2_valid (void)
{
  /* ESC N 21 21 is the first CNS 11643 plane 2 character, U+4E42.  */
  char in[] = { 0x1b, '$', '*', 'H', 0x1b, 0x4e, 0x21, 0x21 };
  run_ss2 ("UTF-8", in, sizeof in, 8, "\xe4\xb9\x82", 3, 0);
}

static void
test_ss2_fragment (void)
{
  /* A truncated SS2 sequence (fewer than four bytes from the ESC) is
     incomplete input, not an illegal sequence: the pointer stops
     on the ESC with EINVAL.  The incompleteness check does not look
     at the payload, so try an invalid and a valid first byte.  */
  static const char payload[] = { 0x7f, 0x21 };
  for (int i = 0; i < 2; i++)
    {
      char in[] = { 'A', 0x1b, 0x4e, payload[i] };
      iconv_t cd = iconv_open ("UTF-8", "ISO-2022-CN-EXT");
      TEST_VERIFY_EXIT (cd != (iconv_t) -1);
      char out[8];
      char *ip = in, *op = out;
      size_t il = sizeof in, ol = sizeof out;
      errno = 0;
      TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) -1);
      TEST_COMPARE (errno, EINVAL);
      TEST_VERIFY (ip == in + 1);
      TEST_COMPARE (il, (size_t) 3);
      TEST_COMPARE_BLOB (out, op - out, "A", 1);
      TEST_COMPARE (iconv_close (cd), 0);
    }
}

static void
test_ss2_payload_matrix (void)
{
  /* Parametrized invalid payloads covering the three rejection
     paths of cns11643l2_to_ucs4: first-byte range check (7f 7f),
     second-byte range check (21 7f), and index upper bound
     (72 45), each in the plain and //IGNORE variants.  With
     //IGNORE the whole four-byte SS2 sequence is skipped from the
     ESC and conversion continues; the ret == -1 / EILSEQ outcome
     with //IGNORE is the established exit-code contract
     (STANDARD_FROM_LOOP_ERR_HANDLER keeps __GCONV_ILLEGAL_INPUT).  */
  static const char payloads[3][2] =
    { { 0x7f, 0x7f }, { 0x21, 0x7f }, { 0x72, 0x45 } };
  for (int i = 0; i < 3; i++)
    {
      char in[9];
      memcpy (in, ss2_desig, sizeof ss2_desig);
      in[4] = 0x1b; in[5] = 0x4e;
      in[6] = payloads[i][0]; in[7] = payloads[i][1]; in[8] = 'B';
      /* plain: error position is the ESC */
      run_ss2 ("UTF-8", in, sizeof in, 4, "", 0, 1);
      /* ignore: whole SS2 sequence skipped, 'B' still converts */
      run_ss2 ("UTF-8//IGNORE", in, sizeof in, 9, "B", 1, 1);
    }
}

static void
test_ss2_state_recovery (void)
{
  /* E2BIG retry: with a one-byte output buffer the ASCII 'A'
     converts and the SS2 character hits E2BIG; after enlarging the
     output buffer the remaining input must convert without any
     lost or duplicated bytes.  This passes on unpatched code too;
     it is a sanity check, not a regression guard.  */
  iconv_t cd = iconv_open ("UTF-8", "ISO-2022-CN-EXT");
  TEST_VERIFY_EXIT (cd != (iconv_t) -1);
  char in[] = { 'A', 0x1b, '$', '*', 'H', 0x1b, 0x4e, 0x21, 0x21, 'B' };
  char out[16];
  char *ip = in, *op = out;
  size_t il = sizeof in, ol = 1;
  errno = 0;
  TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) -1);
  TEST_COMPARE (errno, E2BIG);
  TEST_COMPARE ((size_t) (op - out), (size_t) 1);
  TEST_COMPARE_BLOB (out, op - out, "A", 1);
  op = out;
  ol = sizeof out;
  errno = 0;
  TEST_COMPARE (iconv (cd, &ip, &il, &op, &ol), (size_t) 0);
  TEST_COMPARE (il, (size_t) 0);
  TEST_COMPARE_BLOB (out, op - out, "\xe4\xb9\x82" "B", 4);
  TEST_COMPARE (iconv_close (cd), 0);
}

static int
do_test (void)
{
  iconv_t cd = iconv_open ("ISO-2022-CN-EXT", "UTF-8");
  TEST_VERIFY_EXIT (cd != (iconv_t) -1);

  char *ntf;
  size_t ntfsize;
  char *outbufbase;
  {
    int pgz = getpagesize ();
    TEST_VERIFY_EXIT (pgz > 0);
    ntfsize = 2 * pgz;

    ntf = xmmap (NULL, ntfsize, PROT_READ | PROT_WRITE, MAP_PRIVATE
		 | MAP_ANONYMOUS, -1);
    xmprotect (ntf + pgz, pgz, PROT_NONE);

    outbufbase = ntf + pgz;
  }

  /* Check if SOdesignation escape sequence does not trigger an OOB write.  */
  {
    char inbuf[] = "\xe4\xba\xa4\xe6\x8d\xa2";

    for (int i = 0; i < 9; i++)
      {
	char *inp = inbuf;
	size_t inleft = sizeof (inbuf) - 1;

	char *outp = outbufbase - i;
	size_t outleft = i;

	TEST_VERIFY_EXIT (iconv (cd, &inp, &inleft, &outp, &outleft)
			  == (size_t) -1);
	TEST_COMPARE (errno, E2BIG);

	TEST_VERIFY_EXIT (iconv (cd, NULL, NULL, NULL, NULL) == 0);
      }
  }

  /* Same as before for SS2designation.  */
  {
    char inbuf[] = "㴽 \xe3\xb4\xbd";

    for (int i = 0; i < 14; i++)
      {
	char *inp = inbuf;
	size_t inleft = sizeof (inbuf) - 1;

	char *outp = outbufbase - i;
	size_t outleft = i;

	TEST_VERIFY_EXIT (iconv (cd, &inp, &inleft, &outp, &outleft)
			  == (size_t) -1);
	TEST_COMPARE (errno, E2BIG);

	TEST_VERIFY_EXIT (iconv (cd, NULL, NULL, NULL, NULL) == 0);
      }
  }

  /* Same as before for SS3designation.  */
  {
    char inbuf[] = "劄 \xe5\x8a\x84";

    for (int i = 0; i < 14; i++)
      {
	char *inp = inbuf;
	size_t inleft = sizeof (inbuf) - 1;

	char *outp = outbufbase - i;
	size_t outleft = i;

	TEST_VERIFY_EXIT (iconv (cd, &inp, &inleft, &outp, &outleft)
			  == (size_t) -1);
	TEST_COMPARE (errno, E2BIG);

	TEST_VERIFY_EXIT (iconv (cd, NULL, NULL, NULL, NULL) == 0);
      }
  }

  TEST_VERIFY_EXIT (iconv_close (cd) != -1);

  xmunmap (ntf, ntfsize);

  test_trailing_so_ignore ();
  test_lone_so_plain ();
  test_so_after_ascii ();
  test_lone_so_ignore ();
  test_caller_skip_no_underflow ();
  test_lone_so_tail_caller_skip ();
  test_designated_so ();
  test_ss2_invalid_payload_minimal ();
  test_ss2_valid ();
  test_ss2_fragment ();
  test_ss2_payload_matrix ();
  test_ss2_state_recovery ();

  return 0;
}

#include <support/test-driver.c>
