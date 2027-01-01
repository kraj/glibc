/* Test that UHC/CP949 decoder stops reading at error (bug 35016).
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

#include <errno.h>
#include <iconv.h>
#include <string.h>
#include <support/check.h>
#include <support/next_to_fault.h>

static int
do_test (void)
{
  struct support_next_to_fault ntf
    = support_next_to_fault_allocate (2);
  memcpy (ntf.buffer, "\xa2\xe8", 2);

  /* Test that EILSEQ reporting does not change the input position.  */
  {
    iconv_t cd = iconv_open ("UTF-8", "UHC");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);

    char out_storage[64];
    char *inbuf = ntf.buffer;
    size_t inbytesleft = 2;
    char *outbuf = out_storage;
    size_t outbytesleft = sizeof (out_storage);
    errno = 0;
    TEST_COMPARE (iconv (cd, &inbuf, &inbytesleft, &outbuf, &outbytesleft),
                  (size_t) -1);
    TEST_COMPARE (errno, EILSEQ);
    TEST_VERIFY (inbuf == ntf.buffer);
    TEST_COMPARE (inbytesleft, 2);
    TEST_VERIFY (outbuf == out_storage);
    TEST_COMPARE (outbytesleft, sizeof (out_storage));

    TEST_COMPARE (iconv_close (cd), 0);
  }

  /* Test that the decode error advances the input pointer only once.  */
  {
    iconv_t cd = iconv_open ("UTF-8//IGNORE", "UHC");
    TEST_VERIFY_EXIT (cd != (iconv_t) -1);

    char out_storage[64];
    char *inbuf = ntf.buffer;
    size_t inbytesleft = 2;
    char *outbuf = out_storage;
    size_t outbytesleft = sizeof (out_storage);
    errno = 0;
    TEST_COMPARE (iconv (cd, &inbuf, &inbytesleft, &outbuf, &outbytesleft),
                  (size_t) -1);
    TEST_COMPARE (errno, EILSEQ);
    TEST_VERIFY (inbuf == ntf.buffer + 2);
    TEST_COMPARE (inbytesleft, 0);
    TEST_VERIFY (outbuf == out_storage);
    TEST_COMPARE (outbytesleft, sizeof (out_storage));

    TEST_COMPARE (iconv_close (cd), 0);
  }

  support_next_to_fault_free (&ntf);
  return 0;
}

#include <support/test-driver.c>
