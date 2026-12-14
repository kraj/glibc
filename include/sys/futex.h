#ifndef _SYS_FUTEX_H
#include_next <sys/futex.h>

# ifndef _ISOMAC

# include <time.h>
# include <futex-internal.h>
# include <struct___timespec64.h>

static __always_inline _Bool
__futex_check_flags (unsigned int flags)
{
  return (flags & ~(unsigned int) FUTEX_PRIVATE_FLAG) == 0;
}

/* The kernel rejects a timeout with a negative tv_sec, although it is valid
   and already expired.  Return an equivalent timeout in this case, so the
   kernel still does all the other checks, or ABSTIME otherwise (including
   for an invalid tv_nsec, which the kernel rejects as well).  */
static __always_inline const struct __timespec64 *
__futex_kernel_abstime (const struct __timespec64 *abstime)
{
  static const struct __timespec64 expired = { 0 };
  if (__glibc_unlikely (abstime != NULL && abstime->tv_sec < 0
			&& valid_nanoseconds (abstime->tv_nsec)))
    return &expired;
  return abstime;
}

# if __TIMESIZE == 64
#  define __futex_timedwait_time64 futex_timedwait
# else
extern int __futex_timedwait_time64 (uint32_t *futexp, uint32_t expected,
				     clockid_t clockid,
				     const struct __timespec64 *abstime,
				     unsigned int flags)
     __nonnull ((1));
libc_hidden_proto (__futex_timedwait_time64)
extern int futex_waitv (const struct futex_waiter *waiters,
			unsigned int nwaiters, unsigned int flags,
			const struct __timespec64 *abstime,
			clockid_t clockid)
     __nonnull ((1));
# endif

# endif /* !_ISOMAC */
#endif
