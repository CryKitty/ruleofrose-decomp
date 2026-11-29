// Definitions used by the recovered C/C++ layouts.
#ifndef SDK_STDDEF_H
#define SDK_STDDEF_H

#include "target.h"

#ifndef offsetof
#ifdef TARGET_PS2
#define offsetof(type, member) ((unsigned int)&(((type *)0)->member))
#else
#define offsetof(type, member) __builtin_offsetof(type, member)
#endif
#endif

#endif
