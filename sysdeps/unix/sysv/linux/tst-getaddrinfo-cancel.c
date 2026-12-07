/* Test cancellation during getaddrinfo address selection.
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

#include <mcheck.h>
#include <netdb.h>
#include <pthread.h>
#include <stdbool.h>
#include <support/check.h>
#include <support/descriptors.h>
#include <support/xthread.h>

static void *
lookup (void *closure)
{
  bool *cancel = closure;
  const struct addrinfo hints =
    {
      .ai_family = AF_UNSPEC,
      .ai_socktype = SOCK_STREAM,
      .ai_flags = AI_NUMERICSERV,
    };
  struct addrinfo *result = NULL;

  /* Arrange for cancellation at the first cancellation point inside
     getaddrinfo.  A null node name with AF_UNSPEC produces both IPv4 and
     IPv6 loopback addresses without consulting a name service.  */
  if (*cancel)
    xpthread_cancel (pthread_self ());
  TEST_COMPARE (getaddrinfo (NULL, "80", &hints, &result), 0);
  TEST_VERIFY_EXIT (result != NULL);
  TEST_VERIFY (result->ai_next != NULL);
  freeaddrinfo (result);
  return NULL;
}

static int
do_test (void)
{
  mtrace ();

  bool cancel = true;
  struct support_descriptors *fds = support_descriptors_list ();

  /* Run the canceled lookups first.  A successful lookup could populate
     the interface cache and cause later lookups to skip the netlink query.  */
  for (int i = 0; i < 10; ++i)
    TEST_VERIFY (xpthread_join (xpthread_create (NULL, lookup, &cancel))
		 == PTHREAD_CANCELED);
  support_descriptors_check (fds);

  /* A cancellation during the netlink request must release its lock.  */
  cancel = false;
  lookup (&cancel);
  support_descriptors_check (fds);
  support_descriptors_free (fds);
  return 0;
}

#include <support/test-driver.c>
