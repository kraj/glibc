/* This does not affect fmax and fmaxf, which have their own
   implementations in rvd and rvf: the instruction returns the number for
   a signaling NaN operand where C requires a quiet NaN, so they need an
   explicit check.  Only the fmaximum and fminimum families and hypot use
   these builtins.  */
#if __GNUC_PREREQ (13, 0)
# define USE_FMAX_BUILTIN 1
# define USE_FMAXF_BUILTIN 1
#else
# define USE_FMAX_BUILTIN 0
# define USE_FMAXF_BUILTIN 0
#endif

#define USE_FMAXL_BUILTIN 0
#define USE_FMAXF128_BUILTIN 0
