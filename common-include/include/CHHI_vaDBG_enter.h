// Last updated 20261211
// Make some of these macros empty, according to vaDBG_MAX_LEVEL's value

#if vaDBG_MAX_LEVEL == 0
# ifndef vaDBG_SEE_SYSWIDE
# define vaDBG0(...)
# endif
#define vaDBG1(...)
#define vaDBG2(...)
#define vaDBG3(...)
#define vaDBG4(...)
#define vaDBG5(...)
#endif

#if vaDBG_MAX_LEVEL == 1
#define vaDBG2(...)
#define vaDBG3(...)
#define vaDBG4(...)
#define vaDBG5(...)
#endif

#if vaDBG_MAX_LEVEL == 2
#define vaDBG3(...)
#define vaDBG4(...)
#define vaDBG5(...)
#endif

#if vaDBG_MAX_LEVEL == 3
#define vaDBG4(...)
#define vaDBG5(...)
#endif

#if vaDBG_MAX_LEVEL == 4
#define vaDBG5(...)
#endif
