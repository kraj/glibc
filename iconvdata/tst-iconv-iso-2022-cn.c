/* Tests for ISO-2022-CN SS2 (ESC N) error handling.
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

#include <errno.h>
#include <iconv.h>
#include <string.h>

#include <support/check.h>

/* The SS2 (ESC N) handler must treat the four-byte sequence as one
   unit: on an invalid CNS 11643 plane 2 payload the non-ignore error
   path leaves the input pointer on the ESC byte, and //IGNORE skips
   all four bytes from the ESC instead of leaving the payload bytes
   to be decoded in the currently invoked character set (with ASCII
   invoked, e.g. the printable payload 0x72 0x45 would be converted
   as "rE").  */

/* Common runner: convert in/n with tocode, verify ret/errno, how much
   input was consumed, and the produced output bytes.  */
static void
run_ss2 (const char *tocode, const char *in, size_t n,
	 size_t exp_consumed, const char *exp_out, size_t exp_outlen,
	 int exp_eilseq)
{
  iconv_t cd = iconv_open (tocode, "ISO-2022-CN");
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
test_ss2_invalid_payload_plain (void)
{
  /* Both payload bytes fail the range check; the error is reported
     with the input pointer on the ESC.  */
  char in[9];
  memcpy (in, ss2_desig, sizeof ss2_desig);
  in[4] = 0x1b; in[5] = 0x4e; in[6] = 0x7f; in[7] = 0x7f; in[8] = 'B';
  run_ss2 ("UTF-8", in, sizeof in, 4, "", 0, 1);

  char min[] = { 'A', 0x1b, 0x4e, 0x7f, 0x7f, 'B' };
  run_ss2 ("UTF-8", min, sizeof min, 1, "A", 1, 1);
}

static void
test_ss2_invalid_payload_ignore (void)
{
  /* With //IGNORE the whole four-byte sequence is skipped from the
     ESC and the payload must not leak into the output as ASCII.
     The payload 0x72 0x45 is printable ASCII, so the old code, which
     skipped only ESC N, converted it as "rE".  The ret == -1 /
     EILSEQ outcome with //IGNORE is the established exit-code
     contract (STANDARD_FROM_LOOP_ERR_HANDLER keeps
     __GCONV_ILLEGAL_INPUT).  */
  char in[9];
  memcpy (in, ss2_desig, sizeof ss2_desig);
  in[4] = 0x1b; in[5] = 0x4e; in[6] = 0x72; in[7] = 0x45; in[8] = 'B';
  run_ss2 ("UTF-8//IGNORE", in, sizeof in, 9, "B", 1, 1);

  char min[] = { 'A', 0x1b, 0x4e, 0x72, 0x45, 'B' };
  run_ss2 ("UTF-8//IGNORE", min, sizeof min, 6, "AB", 2, 1);
}

static void
test_ss2_invalid_second_byte_ignore (void)
{
  /* 21 7f fails the second-byte range check; with //IGNORE the
     sequence is skipped (the old code converted the 0x21 as '!').  */
  char in[9];
  memcpy (in, ss2_desig, sizeof ss2_desig);
  in[4] = 0x1b; in[5] = 0x4e; in[6] = 0x21; in[7] = 0x7f; in[8] = 'B';
  run_ss2 ("UTF-8//IGNORE", in, sizeof in, 9, "B", 1, 1);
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
     incomplete input: the pointer stops on the ESC with EINVAL.  */
  char in[] = { 'A', 0x1b, 0x4e, 0x7f };
  iconv_t cd = iconv_open ("UTF-8", "ISO-2022-CN");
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

static int
do_test (void)
{
  test_ss2_invalid_payload_plain ();
  test_ss2_invalid_payload_ignore ();
  test_ss2_invalid_second_byte_ignore ();
  test_ss2_valid ();
  test_ss2_fragment ();
  return 0;
}

#include <support/test-driver.c>
