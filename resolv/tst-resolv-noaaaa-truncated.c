/* Test the RES_NOAAAA resolver with a response that needs to be truncated.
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

#include <arpa/nameser.h>
#include <netdb.h>
#include <resolv.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <support/check.h>
#include <support/next_to_fault.h>
#include <support/resolv_test.h>

/* Used to keep track of the number of TCP queries.  */
static volatile unsigned int queries;

/* This is used to communicate the size of the generated packet from
   the response call to the main test function.  */
static volatile unsigned int packet_size;

/* Can be used to override the RCODE in the response.  Default is success.  */
static volatile int response_rcode;

/* Stop response generation after the header.  */
static volatile bool header_only;

static void
response (const struct resolv_response_context *ctx,
          struct resolv_response_builder *b,
          const char *qname, uint16_t qclass, uint16_t qtype)
{
  /* If not using TCP, just force its use.  This means that send_vc is
     used internally, which performs less query matching therefore can
     produce a response with a really small buffer.  */
  if (!ctx->tcp)
    {
      struct resolv_response_flags flags = {.tc = true};
      resolv_response_init (b, flags);
      resolv_response_add_question (b, qname, qclass, qtype);
      return;
    }

  /* AAAA queries are supposed to be disabled.  */
  TEST_COMPARE (qtype, T_A);
  TEST_COMPARE (qclass, C_IN);
  TEST_COMPARE_STRING (qname, "example.com");
  ++queries;

  struct resolv_response_flags flags = { .rcode = response_rcode, };
  resolv_response_init (b, flags);

  if (!header_only)
    {
      /* Deliberate name mismatch, to exceed the client buffer size.  */
      resolv_response_add_question (b, "longer-subdomain.example.com",
                                    qclass, qtype);

      resolv_response_section (b, ns_s_an);

      resolv_response_open_record (b, qname, qclass, qtype, 60);
      char ipv4[4] = {192, 0, 2, 1};
      resolv_response_add_data (b, &ipv4, sizeof (ipv4));
      resolv_response_close_record (b);
    }

  packet_size = resolv_response_length (b);
}

static void
test_with_size (size_t answer_size, bool do_query)
{
  struct support_next_to_fault ntf
    = support_next_to_fault_allocate (answer_size);
  queries = 0;

  int ret;
  if (do_query)
    {
      printf ("info: testing with res_nquery, buffer size %zu\n", answer_size);
      ret = res_nquery (&_res, "example.com", C_IN, T_A,
                        (unsigned char *) ntf.buffer, ntf.length);
    }
  else
    {
      printf ("info: testing with res_nsend, buffer size %zu\n", answer_size);
      unsigned char querybuf[512];
      ret = res_nmkquery (&_res, QUERY, "example.com", C_IN, T_A,
                          NULL, 0, NULL, querybuf, sizeof (querybuf));
      TEST_VERIFY_EXIT (ret > 0);
      ret = res_nsend (&_res, querybuf, ret,
                       (unsigned char *) ntf.buffer, ntf.length);
    }
  TEST_COMPARE (queries, 1);
  if (response_rcode == 0 || !do_query)
    /* In the A case, we get back the size of the packet in the TCP
       payload. */
    TEST_COMPARE (ret, packet_size);
  else
    {
      /* This is the SERVFAIL case.  */
      TEST_COMPARE (ret, -1);
      TEST_COMPARE (h_errno, TRY_AGAIN);
    }

  /* The AAAA case cannot perform proper rewriting because the
     response is partial.  */
  if (do_query)
    {
      h_errno = 0;
      ret = res_nquery (&_res, "example.com", C_IN, T_AAAA,
                        (unsigned char *) ntf.buffer, ntf.length);
      /* res_nquery translates the FORMERR response.  */
      TEST_COMPARE (ret, -1);
      if (response_rcode == 0)
        TEST_COMPARE (h_errno, NO_RECOVERY);
      else
        /* This is the SERVFAIL case.  */
        TEST_COMPARE (h_errno, TRY_AGAIN);
    }
  else
    {
      unsigned char querybuf[512];
      ret = res_nmkquery (&_res, QUERY, "example.com", C_IN, T_AAAA,
                          NULL, 0, NULL, querybuf, sizeof (querybuf));
      TEST_VERIFY_EXIT (ret > 0);
      ret = res_nsend (&_res, querybuf, ret,
                       (unsigned char *) ntf.buffer, ntf.length);
      TEST_COMPARE (ret, sizeof (HEADER));
    }

  TEST_COMPARE (queries, 2);

  /* Even though res_nquery returned -1, check the buffer contents as
     in the res_nsend case.  The current implementation writes to the
     buffer even if it returns -1 in this case.  */
  {
    /* Produce an aligned copy.  */
    HEADER hdr;
    memcpy (&hdr, ntf.buffer, sizeof (hdr));
    TEST_COMPARE (hdr.rcode, response_rcode ?: FORMERR);
    TEST_COMPARE (hdr.qdcount, htons (0));
    TEST_COMPARE (hdr.ancount, htons (0));
    TEST_COMPARE (hdr.nscount, htons (0));
    TEST_COMPARE (hdr.arcount, htons (0));
  }

  support_next_to_fault_free (&ntf);
}

static int
do_test (void)
{
  struct resolv_test *obj = resolv_test_start
    ((struct resolv_redirect_config)
     {
       .response_callback = response
     });

  _res.options |= RES_NOAAAA;

  printf ("info: UDP-then-TCP test\n");
  for (int do_query = 0; do_query < 2; ++do_query)
    /* This buffer is large enough to store the "example.com"
       question, but not the overlong response.  */
    test_with_size (32, do_query);

  /* Force the use of TCP, so that send_vc is used directly.  This
     way, we can use a smaller answer buffer.  Without TCP, send_dg
     needs the full question section for query matching.  */
  printf ("info: TCP test\n");
  _res.options |= RES_USEVC;
  for (int do_query = 0; do_query < 2; ++do_query)
    /* The size range covers various cut-off points in the reply with
       the long name.  */
    for (int buffer_size = 28; buffer_size <= 45; ++buffer_size)
      test_with_size (buffer_size, do_query);

  printf ("info: test SERVFAIL response\n");
  response_rcode = SERVFAIL;
  for (int do_query = 0; do_query < 2; ++do_query)
    test_with_size (32, do_query);

  printf ("info: test SERVFAIL response (header only)\n");
  header_only = true;
  for (int do_query = 0; do_query < 2; ++do_query)
    test_with_size (32, do_query);

  resolv_test_end (obj);
  return 0;
}

#include <support/test-driver.c>
