/*
 * fmt_x32.c  The printf and scanf family in the 64-bit build. The variable arguments of x32 code are not laid out as
 * Windows' C library expects them, so the format is gone through here, each argument is picked up by its type into a
 * 64-bit slot, and the list is handed over: that is just what Windows calls a va_list
 */

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sys64.h"

#define MAX_SLOTS 64

/* the size the format gives: -2 hh, -1 h, 0 nothing, 1 l, 2 ll/j/z/t, 3 L */
static const char* size_of(const char* p, int* size) {
    *size = 0;
    if (*p == 'h') {
        *size = p[1] == 'h' ? -2 : -1;
        return p + (p[1] == 'h' ? 2 : 1);
    }
    if (*p == 'l') {
        *size = p[1] == 'l' ? 2 : 1;
        return p + (p[1] == 'l' ? 2 : 1);
    }
    if (*p == 'z' || *p == 'j' || *p == 't') {
        *size = 2;              /* size_t and ptrdiff_t are 64 bits wide in x32 on Windows */
        return p + 1;
    }
    if (*p == 'L') {
        *size = 3;
        return p + 1;
    }
    return p;
}

static int collect(const char* p, va_list ap, uint64_t* slot) {
    int n = 0;
    while (*p != 0 && n < MAX_SLOTS - 3) {
        int size;
        if (*p++ != '%') {
            continue;
        }
        if (*p == '%') {
            p++;
            continue;
        }
        while (*p != 0 && strchr("-+ #0'", *p) != NULL) {
            p++;
        }
        if (*p == '*') {
            slot[n++] = (uint64_t)(int64_t)va_arg(ap, int);
            p++;
        } else {
            while (*p >= '0' && *p <= '9') {
                p++;
            }
        }
        if (*p == '.') {
            p++;
            if (*p == '*') {
                slot[n++] = (uint64_t)(int64_t)va_arg(ap, int);
                p++;
            } else {
                while (*p >= '0' && *p <= '9') {
                    p++;
                }
            }
        }
        p = size_of(p, &size);
        switch (*p) {
        case 'd': case 'i':
            slot[n++] = size == 2 ? (uint64_t)va_arg(ap, long long) : (uint64_t)(int64_t)va_arg(ap, int);
            break;
        case 'u': case 'x': case 'X': case 'o':
            slot[n++] = size == 2 ? va_arg(ap, unsigned long long) : (uint64_t)va_arg(ap, unsigned);
            break;
        case 'c':
            slot[n++] = (uint64_t)(int64_t)va_arg(ap, int);
            break;
        case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A': {
            double d = size == 3 ? (double)va_arg(ap, long double) : va_arg(ap, double);
            memcpy(&slot[n++], &d, 8);
            break;
        }
        case 's': case 'p':
            slot[n++] = (uint64_t)(uintptr_t)va_arg(ap, void*);
            break;
        case 0:
            return n;
        default:
            break;              /* %n and the unknown: the port doesn't use them */
        }
        p++;
    }
    return n;
}

int vsnprintf(char* s, size_t n, const char* fmt, va_list ap) {
    uint64_t slot[MAX_SLOTS] = { 0 };
    collect(fmt, ap, slot);
    return sys64_format(s, n, fmt, slot);
}

int vsprintf(char* s, const char* fmt, va_list ap) {
    return vsnprintf(s, 0x7FFFFFFF, fmt, ap);
}

int snprintf(char* s, size_t n, const char* fmt, ...) {
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vsnprintf(s, n, fmt, ap);
    va_end(ap);
    return r;
}

int sprintf(char* s, const char* fmt, ...) {
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vsnprintf(s, 0x7FFFFFFF, fmt, ap);
    va_end(ap);
    return r;
}

int vfprintf(FILE* f, const char* fmt, va_list ap) {
    uint64_t slot[MAX_SLOTS] = { 0 };
    char small[1024];
    char* s = small;
    int n;
    collect(fmt, ap, slot);
    n = sys64_format(small, sizeof small, fmt, slot);
    if (n >= (int)sizeof small) {
        if ((s = malloc((size_t)n + 1)) == NULL) {
            return -1;
        }
        sys64_format(s, (size_t)n + 1, fmt, slot);
    }
    if (n > 0 && fwrite(s, 1, (size_t)n, f) != (size_t)n) {
        n = -1;
    }
    if (s != small) {
        free(s);
    }
    return n;
}

int fprintf(FILE* f, const char* fmt, ...) {
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vfprintf(f, fmt, ap);
    va_end(ap);
    return r;
}

int vprintf(const char* fmt, va_list ap) {
    return vfprintf(stdout, fmt, ap);
}

int printf(const char* fmt, ...) {
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vfprintf(stdout, fmt, ap);
    va_end(ap);
    return r;
}

/* scanf: all it gets is addresses, one for each conversion with no * */
static void pointers(const char* p, va_list ap, uint64_t* slot) {
    int n = 0;
    while (*p != 0 && n < MAX_SLOTS - 1) {
        int size, skip = 0;
        if (*p++ != '%') {
            continue;
        }
        if (*p == '%') {
            p++;
            continue;
        }
        if (*p == '*') {
            skip = 1;
            p++;
        }
        while (*p >= '0' && *p <= '9') {
            p++;
        }
        p = size_of(p, &size);
        if (*p == 0) {
            return;
        }
        if (!skip) {
            slot[n++] = (uint64_t)(uintptr_t)va_arg(ap, void*);
        }
        if (*p == '[') {
            p++;
            if (*p == '^') {
                p++;
            }
            if (*p == ']') {
                p++;
            }
            while (*p != 0 && *p != ']') {
                p++;
            }
        }
        if (*p != 0) {
            p++;
        }
    }
}

int sscanf(const char* s, const char* fmt, ...) {
    uint64_t slot[MAX_SLOTS] = { 0 };
    va_list ap;
    va_start(ap, fmt);
    pointers(fmt, ap, slot);
    va_end(ap);
    return sys64_scan(s, fmt, slot);
}

int fscanf(FILE* f, const char* fmt, ...) {
    uint64_t slot[MAX_SLOTS] = { 0 };
    va_list ap;
    va_start(ap, fmt);
    pointers(fmt, ap, slot);
    va_end(ap);
    return sys64_scan_file(f, fmt, slot);
}

/* SDL's two with variable arguments */
#include <SDL3/SDL.h>

void SDL_Log(SDL_PRINTF_FORMAT_STRING const char* fmt, ...) {
    char s[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s, sizeof s, fmt, ap);
    va_end(ap);
    sys64_sdl_log(s);
}

bool SDL_SetError(SDL_PRINTF_FORMAT_STRING const char* fmt, ...) {
    char s[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s, sizeof s, fmt, ap);
    va_end(ap);
    return sys64_sdl_error(s) != 0;
}
