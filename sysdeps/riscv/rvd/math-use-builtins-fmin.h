/* This does not affect fmin and fminf, which have their own
   implementations in rvd and rvf: the instruction returns the number for
   a signaling NaN operand where C requires a quiet NaN, so they need an
   explicit check.  Only the fmaximum and fminimum families and hypot use
   these builtins.  */
#if __GNUC_PREREQ (13, 0)
# define USE_FMIN_BUILTIN 1
# define USE_FMINF_BUILTIN 1
#else
# define USE_FMIN_BUILTIN 0
# define USE_FMINF_BUILTIN 0
#endif

#define USE_FMINL_BUILTIN 0
#define USE_FMINF128_BUILTIN 0
