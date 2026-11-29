// Make some of these macros empty, according to vaDBG_MAX_LEVEL's value

#if vaDBG_MAX_LEVEL == 0
#define vaDBG1(...)
#define vaDBG2(...)
#define vaDBG3(...)
#endif

#if vaDBG_MAX_LEVEL == 1
#define vaDBG2(...)
#define vaDBG3(...)
#endif

#if vaDBG_MAX_LEVEL == 2
#define vaDBG3(...)
#endif
