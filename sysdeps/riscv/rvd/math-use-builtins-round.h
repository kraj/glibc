#if defined __riscv_zfa && __GNUC_PREREQ (14, 0)
# define USE_ROUND_BUILTIN 1
# define USE_ROUNDF_BUILTIN 1
#else
# define USE_ROUND_BUILTIN 0
# define USE_ROUNDF_BUILTIN 0
#endif

#define USE_ROUNDL_BUILTIN 0
#define USE_ROUNDF128_BUILTIN 0
