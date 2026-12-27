/* features32.h  A minimal C library for the game's and the port's code built as x32: 64-bit instructions with 32-bit
 * pointers (gcc -mx32 -mabi=sysv). It only declares; the 64-bit side (port/x64/glue_*.c), which talks to the real system,
 * provides the rest */
#ifndef FEATURES32_H
#define FEATURES32_H
#if !defined(__ILP32__) || !defined(__x86_64__)
#error "these headers are only for the x32 build (-mx32 -mabi=sysv)"
#endif
#ifndef NULL
#define NULL ((void*)0)
#endif
typedef __SIZE_TYPE__ size_t;       /* 64 bits: the compiler decides; the pointers are 32 */
#define __DEFINED_size_t
#define _SIZE_T
#define _SIZE_T_DEFINED
#endif
