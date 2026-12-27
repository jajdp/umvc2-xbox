#ifndef STDDEF32_H
#define STDDEF32_H
#include <features32.h>
typedef __PTRDIFF_TYPE__ ptrdiff_t;
typedef __WCHAR_TYPE__ wchar_t;
#define __DEFINED_wchar_t
#define offsetof(t, m) __builtin_offsetof(t, m)
typedef struct {
    long long max_align_ll __attribute__((aligned(__alignof__(long long))));
    long double max_align_ld __attribute__((aligned(__alignof__(long double))));
} max_align_t;
#endif
/* GCC's headers ask for wint_t on its own */
#ifdef __need_wint_t
#undef __need_wint_t
#endif
