/* Basic tests for Linux membarrier.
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
#include <sched.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <support/check.h>
#include <support/xstdio.h>
#include <support/xthread.h>
#include <sys/membarrier.h>

static pthread_barrier_t barrier;

/* Return 1 if the kernel runs some CPUs in nohz_full mode, 0 if it does
   not, and -1 if this cannot be determined (sysfs is not available).  */
static int
nohz_full (void)
{
  FILE *f = fopen ("/sys/devices/system/cpu/nohz_full", "r");
  if (f == NULL)
    /* The file only exists if the kernel supports nohz_full.  */
    return access ("/sys/devices/system/cpu", F_OK) == 0 ? 0 : -1;
  /* The file lists the nohz_full CPUs.  If there is none, Linux 6.19 and
     later print an empty line, while earlier versions print either an empty
     line or (null) padded with spaces to the number of possible CPUs (if the
     CPU mask is not allocated).  */
  char buf[32];
  bool cpus = (fscanf (f, "%31s", buf) == 1 && strcmp (buf, "(null)") != 0);
  xfclose (f);
  return cpus;
}

static void *
thread_func (void *closure)
{
  xpthread_barrier_wait (&barrier);
  return NULL;
}

/* Check the private expedited command CMD, which requires the process to
   register first with REGISTER.  Return REGISTER if the kernel supports
   the command, and 0 otherwise.  */
static int
check_private_expedited (int mask, int cmd, int reg, const char *name)
{
  if (!(mask & cmd))
    {
      printf ("info: %s not supported\n", name);
      TEST_VERIFY (!(mask & reg));
      TEST_COMPARE (membarrier (reg, 0, 0), -1);
      TEST_COMPARE (errno, EINVAL);
      TEST_COMPARE (membarrier (cmd, 0, 0), -1);
      TEST_COMPARE (errno, EINVAL);
      return 0;
    }

  TEST_VERIFY (mask & reg);
  TEST_COMPARE (membarrier (cmd, 0, 0), -1);
  TEST_COMPARE (errno, EPERM);
  TEST_COMPARE (membarrier (reg, 0, 0), 0);
  TEST_COMPARE (membarrier (cmd, 0, 0), 0);
  return reg;
}

static int
do_test (void)
{
  int mask = membarrier (MEMBARRIER_CMD_QUERY, 0, 0);
  if (mask == -1 && errno == ENOSYS)
    FAIL_UNSUPPORTED ("membarrier is not supported by the kernel");
  TEST_VERIFY_EXIT (mask >= 0);
  printf ("info: supported commands: 0x%x\n", mask);

  /* Flags are only accepted by MEMBARRIER_CMD_PRIVATE_EXPEDITED_RSEQ.  */
  TEST_COMPARE (membarrier (MEMBARRIER_CMD_QUERY, MEMBARRIER_CMD_FLAG_CPU, 0),
		-1);
  TEST_COMPARE (errno, EINVAL);

  TEST_COMPARE (membarrier (MEMBARRIER_CMD_GET_REGISTRATIONS << 1, 0, 0), -1);
  TEST_COMPARE (errno, EINVAL);

  /* MEMBARRIER_CMD_SHARED, the original name of MEMBARRIER_CMD_GLOBAL, is
     implemented by every kernel with membarrier.  It is not compatible with
     nohz_full CPUs, so such kernels neither report nor accept it.  */
  _Static_assert (MEMBARRIER_CMD_SHARED == MEMBARRIER_CMD_GLOBAL,
		  "MEMBARRIER_CMD_SHARED != MEMBARRIER_CMD_GLOBAL");
  int nohz = nohz_full ();
  if (nohz == 0)
    TEST_VERIFY (mask & MEMBARRIER_CMD_SHARED);
  else if (nohz == 1)
    TEST_VERIFY (!(mask & MEMBARRIER_CMD_SHARED));
  if (mask & MEMBARRIER_CMD_SHARED)
    TEST_COMPARE (membarrier (MEMBARRIER_CMD_SHARED, 0, 0), 0);
  else
    {
      printf ("info: MEMBARRIER_CMD_SHARED not supported (nohz_full: %d)\n",
	      nohz);
      TEST_COMPARE (membarrier (MEMBARRIER_CMD_SHARED, 0, 0), -1);
      TEST_COMPARE (errno, EINVAL);
    }
  TEST_COMPARE (membarrier (MEMBARRIER_CMD_SHARED, MEMBARRIER_CMD_FLAG_CPU, 0),
		-1);
  TEST_COMPARE (errno, EINVAL);

  if (mask & MEMBARRIER_CMD_GET_REGISTRATIONS)
    TEST_COMPARE (membarrier (MEMBARRIER_CMD_GET_REGISTRATIONS, 0, 0), 0);
  int regs = 0;

  if (mask & MEMBARRIER_CMD_GLOBAL_EXPEDITED)
    {
      TEST_VERIFY (mask & MEMBARRIER_CMD_REGISTER_GLOBAL_EXPEDITED);
      /* The registration is only needed to receive the barriers.  */
      TEST_COMPARE (membarrier (MEMBARRIER_CMD_GLOBAL_EXPEDITED, 0, 0), 0);
      TEST_COMPARE (membarrier (MEMBARRIER_CMD_REGISTER_GLOBAL_EXPEDITED,
				0, 0), 0);
      TEST_COMPARE (membarrier (MEMBARRIER_CMD_GLOBAL_EXPEDITED, 0, 0), 0);
      regs |= MEMBARRIER_CMD_REGISTER_GLOBAL_EXPEDITED;
    }
  else
    {
      printf ("info: MEMBARRIER_CMD_GLOBAL_EXPEDITED not supported\n");
      TEST_COMPARE (membarrier (MEMBARRIER_CMD_GLOBAL_EXPEDITED, 0, 0), -1);
      TEST_COMPARE (errno, EINVAL);
    }

  /* Keep a second thread alive, so the private expedited commands are not
     handled as single-threaded processes.  */
  xpthread_barrier_init (&barrier, NULL, 2);
  pthread_t thr = xpthread_create (NULL, thread_func, NULL);

  regs |= check_private_expedited (mask, MEMBARRIER_CMD_PRIVATE_EXPEDITED,
				   MEMBARRIER_CMD_REGISTER_PRIVATE_EXPEDITED,
				   "MEMBARRIER_CMD_PRIVATE_EXPEDITED");
  regs |= check_private_expedited
    (mask, MEMBARRIER_CMD_PRIVATE_EXPEDITED_SYNC_CORE,
     MEMBARRIER_CMD_REGISTER_PRIVATE_EXPEDITED_SYNC_CORE,
     "MEMBARRIER_CMD_PRIVATE_EXPEDITED_SYNC_CORE");
  regs |= check_private_expedited
    (mask, MEMBARRIER_CMD_PRIVATE_EXPEDITED_RSEQ,
     MEMBARRIER_CMD_REGISTER_PRIVATE_EXPEDITED_RSEQ,
     "MEMBARRIER_CMD_PRIVATE_EXPEDITED_RSEQ");

  if (mask & MEMBARRIER_CMD_PRIVATE_EXPEDITED_RSEQ)
    {
      /* Restrict the barrier to the current CPU.  */
      int cpu = sched_getcpu ();
      if (cpu < 0)
	cpu = 0;
      TEST_COMPARE (membarrier (MEMBARRIER_CMD_PRIVATE_EXPEDITED_RSEQ,
				MEMBARRIER_CMD_FLAG_CPU, cpu), 0);

      TEST_COMPARE (membarrier (MEMBARRIER_CMD_PRIVATE_EXPEDITED_RSEQ,
				MEMBARRIER_CMD_FLAG_CPU << 1, cpu), -1);
      TEST_COMPARE (errno, EINVAL);
    }

  if (mask & MEMBARRIER_CMD_GET_REGISTRATIONS)
    TEST_COMPARE (membarrier (MEMBARRIER_CMD_GET_REGISTRATIONS, 0, 0), regs);

  xpthread_barrier_wait (&barrier);
  xpthread_join (thr);
  xpthread_barrier_destroy (&barrier);

  return 0;
}

#include <support/test-driver.c>
