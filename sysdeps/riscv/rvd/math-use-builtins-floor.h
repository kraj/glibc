#if defined __riscv_zfa && __GNUC_PREREQ (14, 0)
# define USE_FLOOR_BUILTIN 1
# define USE_FLOORF_BUILTIN 1
#else
# define USE_FLOOR_BUILTIN 0
# define USE_FLOORF_BUILTIN 0
#endif

#define USE_FLOORL_BUILTIN 0
#define USE_FLOORF128_BUILTIN 0
