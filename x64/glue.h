/*
 * glue.h  The 64-bit layer: what the game and the port, built with 32-bit pointers (x32), ask the system for. Each
 * function they call by its name is here with x32_ before it, and with System V's calling convention. On this side it is
 * all ordinary 64-bit Windows, with 64-bit addresses, so there are two rules:
 *
 *   - no pointer crosses to the x32 side without going through LOW(): it has to fit in 32 bits. Everybody's memory (the
 *     game's, the port's and SDL's) comes from a zone of our own below 4 GB (glue_mem.c);
 *   - the x32 code only runs on stacks in that zone, as it keeps the addresses of its variables in 32 bits. What Windows
 *     or SDL call from their own threads goes through call32(), which changes stacks
 */
#ifndef GLUE_H
#define GLUE_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SYSV __attribute__((sysv_abi))
typedef uint32_t P32;                               /* a pointer of the x32 side */
#define AT(type, p) ((type)(uintptr_t)(uint32_t)(p))
#define LOW(p) glue_low((p), __func__)

/* glue_mem.c */
int glue_zone_open(void);                           /* the zone and the game's RAM, set aside; 0 if they couldn't be */
void* zone_malloc(size_t n);
void* zone_calloc(size_t n, size_t size);
void* zone_realloc(void* p, size_t n);
void zone_free(void* p);
P32 zone_string(const char* s);                     /* a string that no longer changes, where the x32 side can see it */
void glue_low_fail(const void* p, const char* who) __attribute__((noreturn));
uint64_t call32(P32 fn, uint64_t a, uint64_t b, uint64_t c, uint64_t d);    /* an x32 function, on a low stack */
void glue_on_low_stack(void (*fn)(void*), void* arg, size_t size);          /* one of ours, on a new low stack */
void glue_faults(void);                             /* the division by zero and the crash report */
void glue_fatal(const char* fmt, ...) __attribute__((noreturn));
void glue_log(const char* fmt, ...);                /* umvc2-64.log, beside the saves; only the odd things */
extern char glue_home[1024];                        /* the folder of the data and the saves, with its last slash */

/* glue_crt.c */
void glue_crt_start(void);
int glue_format(char* out, size_t size, const char* fmt, const void* slots);
wchar_t* glue_wide(const char* s, wchar_t* out, size_t n);      /* UTF-8 to UTF-16; out */

/* what depends on where it runs: uwp/glue_uwp.cpp */
void* glue_reserve(uintptr_t at, size_t size);
int glue_commit(void* at, size_t size);
void glue_release(void* at, size_t size);           /* no longer committed */
void* glue_kernel(const char* name);                /* a function of kernelbase's or kernel32's, or NULL */
void glue_box(const char* text);

/* the program: main() in sdl/main_sdl.c */
SYSV int port_main(int argc, P32 argv);
int glue_run(int argc, char** argv);                /* everything here started, and port_main on its stack */

static inline P32 glue_low(const void* p, const char* who) {
    if ((uintptr_t)p >> 32) {
        glue_low_fail(p, who);
    }
    return (P32)(uintptr_t)p;
}

#ifdef __cplusplus
}
#endif

#endif
