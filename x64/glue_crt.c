/*
 * glue_crt.c  The C library that the x32 code sees (the include folder here), laid over Windows' own. What has the same
 * shape on both sides goes straight through; the files, the dates and the strings the system gives have a copy below 4 GB
 * here. File names are UTF-8, and the operations are the POSIX ones the port expects outside Windows (rename goes over
 * whatever is there)
 */
#include "glue.h"

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <locale.h>
#include <math.h>
#include <share.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <direct.h>

int x32_errno32;
#define FAIL() (x32_errno32 = errno)

/* ---- strings and memory ---- */

SYSV P32 x32_memcpy(P32 to, P32 from, size_t n) { memcpy(AT(void*, to), AT(const void*, from), n); return to; }
SYSV P32 x32_memmove(P32 to, P32 from, size_t n) { memmove(AT(void*, to), AT(const void*, from), n); return to; }
SYSV P32 x32_memset(P32 p, int c, size_t n) { memset(AT(void*, p), c, n); return p; }
SYSV int x32_memcmp(P32 a, P32 b, size_t n) { return memcmp(AT(const void*, a), AT(const void*, b), n); }
SYSV P32 x32_memchr(P32 p, int c, size_t n) { return LOW(memchr(AT(const void*, p), c, n)); }
SYSV P32 x32_strcpy(P32 to, P32 from) { strcpy(AT(char*, to), AT(const char*, from)); return to; }
SYSV P32 x32_strncpy(P32 to, P32 from, size_t n) { strncpy(AT(char*, to), AT(const char*, from), n); return to; }
SYSV P32 x32_strcat(P32 to, P32 from) { strcat(AT(char*, to), AT(const char*, from)); return to; }
SYSV P32 x32_strncat(P32 to, P32 from, size_t n) { strncat(AT(char*, to), AT(const char*, from), n); return to; }
SYSV int x32_strcmp(P32 a, P32 b) { return strcmp(AT(const char*, a), AT(const char*, b)); }
SYSV int x32_strncmp(P32 a, P32 b, size_t n) { return strncmp(AT(const char*, a), AT(const char*, b), n); }
SYSV int x32_strcoll(P32 a, P32 b) { return strcmp(AT(const char*, a), AT(const char*, b)); }
SYSV int x32_strcasecmp(P32 a, P32 b) { return _stricmp(AT(const char*, a), AT(const char*, b)); }
SYSV int x32_strncasecmp(P32 a, P32 b, size_t n) { return _strnicmp(AT(const char*, a), AT(const char*, b), n); }
SYSV P32 x32_strchr(P32 s, int c) { return LOW(strchr(AT(const char*, s), c)); }
SYSV P32 x32_strrchr(P32 s, int c) { return LOW(strrchr(AT(const char*, s), c)); }
SYSV P32 x32_strstr(P32 s, P32 what) { return LOW(strstr(AT(const char*, s), AT(const char*, what))); }
SYSV P32 x32_strpbrk(P32 s, P32 set) { return LOW(strpbrk(AT(const char*, s), AT(const char*, set))); }
SYSV size_t x32_strlen(P32 s) { return strlen(AT(const char*, s)); }
SYSV size_t x32_strnlen(P32 s, size_t n) { return strnlen(AT(const char*, s), n); }
SYSV size_t x32_strspn(P32 s, P32 set) { return strspn(AT(const char*, s), AT(const char*, set)); }
SYSV size_t x32_strcspn(P32 s, P32 set) { return strcspn(AT(const char*, s), AT(const char*, set)); }
SYSV P32 x32_strtok(P32 s, P32 sep) { return LOW(strtok(AT(char*, s), AT(const char*, sep))); }
SYSV int x32_tolower(int c) { return tolower(c); }
SYSV int x32_toupper(int c) { return toupper(c); }
SYSV int x32_isxdigit(int c) { return isxdigit(c); }
SYSV P32 x32_strerror(int e) { return zone_string(strerror(e)); }

SYSV P32 x32_strndup(P32 s, size_t n) {
    size_t len = strnlen(AT(const char*, s), n);
    char* p = zone_malloc(len + 1);
    if (p != NULL) {
        memcpy(p, AT(const char*, s), len);
        p[len] = 0;
    }
    return LOW(p);
}

SYSV P32 x32_strdup(P32 s) { return x32_strndup(s, (size_t)-1 >> 1); }

/* ---- numbers ---- */

static void end_at(P32 end, char* at) {
    if (end != 0) {
        *AT(P32*, end) = LOW(at);
    }
}

#define NUMBER(type, name, call)                          \
    SYSV type x32_##name(P32 s, P32 end, int base) {      \
        char* at = NULL;                                  \
        type v;                                           \
        errno = 0;                                        \
        v = call(AT(const char*, s), &at, base);          \
        if (errno != 0) {                                 \
            FAIL();                                       \
        }                                                 \
        end_at(end, at);                                  \
        return v;                                         \
    }
NUMBER(long, strtol, strtol)
NUMBER(unsigned long, strtoul, strtoul)
NUMBER(long long, strtoll, _strtoi64)
NUMBER(unsigned long long, strtoull, _strtoui64)

SYSV double x32_strtod(P32 s, P32 end) {
    char* at = NULL;
    double v = strtod(AT(const char*, s), &at);
    end_at(end, at);
    return v;
}

SYSV float x32_strtof(P32 s, P32 end) {
    char* at = NULL;
    float v = strtof(AT(const char*, s), &at);
    end_at(end, at);
    return v;
}

SYSV int x32_atoi(P32 s) { return atoi(AT(const char*, s)); }
SYSV long x32_atol(P32 s) { return atol(AT(const char*, s)); }
SYSV long long x32_atoll(P32 s) { return _atoi64(AT(const char*, s)); }
SYSV double x32_atof(P32 s) { return atof(AT(const char*, s)); }

/* libgcc's, whose own version follows the other calling convention */
SYSV int x32___popcountdi2(unsigned long long v) {
    v = v - ((v >> 1) & 0x5555555555555555ull);
    v = (v & 0x3333333333333333ull) + ((v >> 2) & 0x3333333333333333ull);
    return (int)((((v + (v >> 4)) & 0x0F0F0F0F0F0F0F0Full) * 0x0101010101010101ull) >> 56);
}

/* ---- maths ---- */

#define ONE(name) SYSV double x32_##name(double x) { return name(x); }
#define ONEF(name) SYSV float x32_##name(float x) { return name(x); }
#define TWOF(name) SYSV float x32_##name(float x, float y) { return name(x, y); }
ONE(sin) ONE(cos) ONE(tan) ONE(sqrt) ONE(floor) ONE(ceil) ONE(exp) ONE(log) ONE(log2) ONE(log10) ONE(fabs) ONE(round)
ONE(atan) ONE(asin) ONE(acos)
ONEF(sinf) ONEF(cosf) ONEF(tanf) ONEF(sqrtf) ONEF(floorf) ONEF(ceilf) ONEF(expf) ONEF(exp2f) ONEF(logf) ONEF(log2f)
ONEF(log10f) ONEF(roundf) ONEF(truncf) ONEF(atanf) ONEF(asinf) ONEF(acosf)
TWOF(powf) TWOF(fmodf) TWOF(atan2f) TWOF(hypotf) TWOF(fmaxf) TWOF(fminf)
SYSV double x32_pow(double x, double y) { return pow(x, y); }
SYSV double x32_fmod(double x, double y) { return fmod(x, y); }
SYSV double x32_atan2(double x, double y) { return atan2(x, y); }
SYSV double x32_hypot(double x, double y) { return hypot(x, y); }
SYSV double x32_fmax(double x, double y) { return fmax(x, y); }
SYSV double x32_fmin(double x, double y) { return fmin(x, y); }
SYSV float x32_ldexpf(float x, int e) { return (float)ldexp(x, e); }
SYSV double x32_ldexp(double x, int e) { return ldexp(x, e); }
SYSV float x32_frexpf(float x, P32 e) { return (float)frexp(x, AT(int*, e)); }
SYSV double x32_frexp(double x, P32 e) { return frexp(x, AT(int*, e)); }
SYSV long x32_lroundf(float x) { return lroundf(x); }
SYSV long x32_lround(double x) { return lround(x); }
SYSV long x32_lrint(double x) { return lrint(x); }
SYSV long x32_lrintf(float x) { return lrintf(x); }

SYSV void x32_sincosf(float x, P32 s, P32 c) {
    *AT(float*, s) = sinf(x);
    *AT(float*, c) = cosf(x);
}

/* ---- sorting and searching: what compares is an x32 function, and this is already its stack ---- */

typedef SYSV int (*COMPARE32)(P32, P32);

static int __cdecl compare(void* f, const void* a, const void* b) {
    return ((COMPARE32)f)((P32)(uintptr_t)a, (P32)(uintptr_t)b);
}

SYSV void x32_qsort(P32 base, size_t n, size_t size, P32 cmp) {
    /* Windows' own, so that ties end up as in the 32-bit build */
    qsort_s(AT(void*, base), n, size, compare, AT(void*, cmp));
}

SYSV P32 x32_bsearch(P32 key, P32 base, size_t n, size_t size, P32 cmp) {
    return LOW(bsearch_s(AT(const void*, key), AT(const void*, base), n, size, compare, AT(void*, cmp)));
}

/* ---- file names ---- */

wchar_t* glue_wide(const char* s, wchar_t* out, size_t n) {
    if (MultiByteToWideChar(CP_UTF8, 0, s, -1, out, (int)n) == 0) {
        out[0] = 0;
    }
    return out;
}

#define WIDE(name, path) wchar_t name[1500]; glue_wide(AT(const char*, path), name, 1500)

static int win_fail(void) {
    DWORD e = GetLastError();
    x32_errno32 = e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND || e == ERROR_INVALID_NAME ? ENOENT
                  : e == ERROR_ALREADY_EXISTS || e == ERROR_FILE_EXISTS                             ? EEXIST
                  : e == ERROR_DISK_FULL || e == ERROR_HANDLE_DISK_FULL                             ? ENOSPC
                  : e == ERROR_DIR_NOT_EMPTY                                                        ? ENOTEMPTY
                                                                                                    : EACCES;
    return -1;
}

/* ---- files ---- */

typedef struct {
    FILE* f;
} FILE32;

static FILE32 std_file[3];          /* in the program itself: below 4 GB */
P32 x32_stdin32, x32_stdout32, x32_stderr32;

static P32 file_new(FILE* f) {
    FILE32* p;
    if (f == NULL) {
        FAIL();
        return 0;
    }
    if ((p = zone_malloc(sizeof *p)) == NULL) {
        fclose(f);
        x32_errno32 = ENOMEM;
        return 0;
    }
    p->f = f;
    return LOW(p);
}

#define F(p) (AT(FILE32*, p)->f)

SYSV P32 x32_fopen(P32 path, P32 mode) {
    wchar_t m[16];
    WIDE(name, path);
    return file_new(_wfopen(name, glue_wide(AT(const char*, mode), m, 16)));
}

SYSV P32 x32_fdopen(int fd, P32 mode) { return file_new(_fdopen(fd, AT(const char*, mode))); }

SYSV int x32_fclose(P32 f) {
    FILE32* p = AT(FILE32*, f);
    int r = fclose(p->f);
    if (r != 0) {
        FAIL();
    }
    if (p < std_file || p >= std_file + 3) {
        zone_free(p);
    }
    return r;
}

SYSV size_t x32_fread(P32 p, size_t size, size_t n, P32 f) { return fread(AT(void*, p), size, n, F(f)); }

SYSV size_t x32_fwrite(P32 p, size_t size, size_t n, P32 f) {
    size_t r = fwrite(AT(const void*, p), size, n, F(f));
    if (r != n) {
        FAIL();
    }
    return r;
}

SYSV int x32_fseek(P32 f, long at, int from) { return fseek(F(f), at, from); }
SYSV int x32_fseeko(P32 f, long long at, int from) { return _fseeki64(F(f), at, from); }
SYSV long x32_ftell(P32 f) { return ftell(F(f)); }
SYSV long long x32_ftello(P32 f) { return _ftelli64(F(f)); }
SYSV void x32_rewind(P32 f) { rewind(F(f)); }

SYSV int x32_fflush(P32 f) {
    int r = fflush(f != 0 ? F(f) : NULL);
    if (r != 0) {
        FAIL();
    }
    return r;
}

SYSV int x32_feof(P32 f) { return feof(F(f)); }
SYSV int x32_ferror(P32 f) { return ferror(F(f)); }
SYSV void x32_clearerr(P32 f) { clearerr(F(f)); }
SYSV int x32_fileno(P32 f) { return _fileno(F(f)); }
/* the buffer the x32 code gives will do: it's ordinary memory */
SYSV int x32_setvbuf(P32 f, P32 buf, int mode, size_t size) {
    return setvbuf(F(f), AT(char*, buf), mode == 0 ? _IOFBF : mode == 1 ? _IOLBF : _IONBF, size);
}
SYSV int x32_fgetc(P32 f) { return fgetc(F(f)); }
SYSV int x32_getc(P32 f) { return fgetc(F(f)); }
SYSV int x32_ungetc(int c, P32 f) { return ungetc(c, F(f)); }
SYSV P32 x32_fgets(P32 s, int n, P32 f) { return fgets(AT(char*, s), n, F(f)) != NULL ? s : 0; }
SYSV int x32_fputc(int c, P32 f) { return fputc(c, F(f)); }
SYSV int x32_putc(int c, P32 f) { return fputc(c, F(f)); }
SYSV int x32_putchar(int c) { return fputc(c, stdout); }
SYSV int x32_fputs(P32 s, P32 f) { return fputs(AT(const char*, s), F(f)); }
SYSV int x32_puts(P32 s) { return puts(AT(const char*, s)); }

SYSV int x32_remove(P32 path) {
    WIDE(name, path);
    if (_wremove(name) == 0) {
        return 0;
    }
    if (GetFileAttributesW(name) != INVALID_FILE_ATTRIBUTES && (GetFileAttributesW(name) & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        return RemoveDirectoryW(name) ? 0 : win_fail();
    }
    FAIL();
    return -1;
}

static int rename_over(P32 from, P32 to, DWORD flags) {
    wchar_t a[1500], b[1500];
    glue_wide(AT(const char*, from), a, 1500);
    glue_wide(AT(const char*, to), b, 1500);
    return MoveFileExW(a, b, MOVEFILE_REPLACE_EXISTING | flags) ? 0 : win_fail();
}

SYSV int x32_rename(P32 from, P32 to) { return rename_over(from, to, 0); }

/* an antivirus or a copy to the cloud may hold the file for a moment: it's asked for again, for 71 ms in all, as in
   sdl/save_replace_win32.c */
SYSV int x32_sys64_take_name(P32 from, P32 to) {
    static const DWORD waits[] = { 0, 1, 10, 20, 40 };
    size_t i;
    for (i = 0; i < sizeof waits / sizeof *waits; i++) {
        DWORD e;
        if (waits[i] != 0) {
            Sleep(waits[i]);
        }
        if (rename_over(from, to, MOVEFILE_WRITE_THROUGH) == 0) {
            return 1;
        }
        e = GetLastError();
        if (e != ERROR_ACCESS_DENIED && e != ERROR_SHARING_VIOLATION && e != ERROR_LOCK_VIOLATION) {
            return 0;
        }
    }
    return 0;
}

SYSV int x32_sys64_flush_file(P32 f) { return fflush(F(f)) == 0 && _commit(_fileno(F(f))) == 0 ? 0 : -1; }

SYSV P32 x32_sys64_open_new(P32 path) {
    char* name = AT(char*, path);
    size_t n = strlen(name);
    static LONG turn;
    int tries;
    for (tries = 0; n >= 6 && tries < 1000; tries++) {
        wchar_t w[1500];
        unsigned v = (GetTickCount() * 31u + GetCurrentProcessId() * 7919u + (unsigned)InterlockedIncrement(&turn)) % 1000000u;
        int fd;
        FILE* f;
        snprintf(name + n - 6, 7, "%06u", v);
        if (_wsopen_s(&fd, glue_wide(name, w, 1500), _O_CREAT | _O_EXCL | _O_RDWR | _O_BINARY | _O_NOINHERIT, _SH_DENYNO,
                      _S_IREAD | _S_IWRITE) == 0) {
            /* for reading too: save_replace.c reads back what it wrote before taking it as good */
            if ((f = _fdopen(fd, "w+b")) == NULL) {
                _close(fd);
            }
            return file_new(f);
        }
        if (errno != EEXIST) {
            break;
        }
        memset(name + n - 6, 'X', 6);
    }
    FAIL();
    return 0;
}

/* the x32 side's flags are Linux's (include/fcntl.h) */
SYSV int x32_open(P32 path, int flags, int mode) {
    int fd = -1, f = _O_BINARY | _O_NOINHERIT | (flags & 3);
    WIDE(name, path);
    f |= (flags & 0100 ? _O_CREAT : 0) | (flags & 0200 ? _O_EXCL : 0) | (flags & 01000 ? _O_TRUNC : 0) |
         (flags & 02000 ? _O_APPEND : 0);
    (void)mode;
    if (_wsopen_s(&fd, name, f, _SH_DENYNO, _S_IREAD | _S_IWRITE) != 0) {
        FAIL();
        return -1;
    }
    return fd;
}

SYSV int x32_close(int fd) { return _close(fd); }
SYSV long long x32_read(int fd, P32 p, size_t n) { return _read(fd, AT(void*, p), n > 1u << 30 ? 1u << 30 : (unsigned)n); }
SYSV long long x32_write(int fd, P32 p, size_t n) { return _write(fd, AT(const void*, p), n > 1u << 30 ? 1u << 30 : (unsigned)n); }
SYSV long long x32_lseek(int fd, long long at, int from) { return _lseeki64(fd, at, from); }
SYSV int x32_fsync(int fd) { return _commit(fd); }

/* include/sys/stat.h */
typedef struct {
    uint32_t dev, mode;
    uint64_t ino;
    uint32_t nlink, uid, gid, pad;
    int64_t size, atime, mtime, ctime;
} STAT32;

static int stat_out(int r, const struct _stat64* s, P32 out) {
    STAT32* o = AT(STAT32*, out);
    if (r != 0) {
        FAIL();
        return -1;
    }
    memset(o, 0, sizeof *o);
    o->dev = (uint32_t)s->st_dev, o->mode = s->st_mode, o->nlink = (uint32_t)s->st_nlink, o->size = s->st_size;
    o->atime = s->st_atime, o->mtime = s->st_mtime, o->ctime = s->st_ctime;
    return 0;
}

SYSV int x32_stat(P32 path, P32 out) {
    struct _stat64 s;
    size_t n;
    WIDE(name, path);
    /* Windows doesn't know a folder with the slash on */
    for (n = wcslen(name); n > 3 && (name[n - 1] == L'/' || name[n - 1] == L'\\'); n--) {
        name[n - 1] = 0;
    }
    return stat_out(_wstat64(name, &s), &s, out);
}

SYSV int x32_lstat(P32 path, P32 out) { return x32_stat(path, out); }

SYSV int x32_fstat(int fd, P32 out) {
    struct _stat64 s;
    return stat_out(_fstat64(fd, &s), &s, out);
}

SYSV int x32_mkdir(P32 path, uint32_t mode) {
    WIDE(name, path);
    (void)mode;
    if (_wmkdir(name) != 0) {
        FAIL();
        return -1;
    }
    return 0;
}

/* include/dirent.h */
typedef struct {
    uint64_t ino;
    unsigned char type;
    char name[260 * 3];
} DIRENT32;

typedef struct {
    HANDLE h;
    int first;
    WIN32_FIND_DATAW d;
    DIRENT32 e;
    wchar_t pattern[1500];
} DIR32;

SYSV P32 x32_opendir(P32 path) {
    DIR32* d = zone_calloc(1, sizeof *d);
    size_t n;
    if (d == NULL) {
        x32_errno32 = ENOMEM;
        return 0;
    }
    glue_wide(AT(const char*, path), d->pattern, 1490);
    n = wcslen(d->pattern);
    wcscpy(d->pattern + n, n > 0 && (d->pattern[n - 1] == L'/' || d->pattern[n - 1] == L'\\') ? L"*" : L"/*");
    d->h = FindFirstFileExW(d->pattern, FindExInfoBasic, &d->d, FindExSearchNameMatch, NULL, 0);
    if (d->h == INVALID_HANDLE_VALUE) {
        win_fail();
        zone_free(d);
        return 0;
    }
    d->first = 1;
    return LOW(d);
}

SYSV P32 x32_readdir(P32 p) {
    DIR32* d = AT(DIR32*, p);
    if (d->h == INVALID_HANDLE_VALUE || (!d->first && !FindNextFileW(d->h, &d->d))) {
        return 0;
    }
    d->first = 0;
    d->e.type = d->d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? 4 : 8;
    if (WideCharToMultiByte(CP_UTF8, 0, d->d.cFileName, -1, d->e.name, sizeof d->e.name, NULL, NULL) == 0) {
        d->e.name[0] = 0;
    }
    return LOW(&d->e);
}

SYSV void x32_rewinddir(P32 p) {
    DIR32* d = AT(DIR32*, p);
    if (d->h != INVALID_HANDLE_VALUE) {
        FindClose(d->h);
    }
    d->h = FindFirstFileExW(d->pattern, FindExInfoBasic, &d->d, FindExSearchNameMatch, NULL, 0);
    d->first = 1;
}

SYSV int x32_closedir(P32 p) {
    DIR32* d = AT(DIR32*, p);
    if (d->h != INVALID_HANDLE_VALUE) {
        FindClose(d->h);
    }
    zone_free(d);
    return 0;
}

/* ---- printf and scanf: fmt_x32.c's list of slots is what Windows calls a va_list ---- */

int glue_format(char* out, size_t size, const char* fmt, const void* slots) {
    va_list ap;
    memcpy(&ap, &slots, sizeof slots);
    return __stdio_common_vsprintf(_CRT_INTERNAL_PRINTF_STANDARD_SNPRINTF_BEHAVIOR, out, size, fmt, NULL, ap);
}

SYSV int x32_sys64_format(P32 out, size_t size, P32 fmt, P32 slots) {
    return glue_format(AT(char*, out), size, AT(const char*, fmt), AT(const void*, slots));
}

SYSV int x32_sys64_scan(P32 s, P32 fmt, P32 slots) {
    const void* p = AT(const void*, slots);
    va_list ap;
    memcpy(&ap, &p, sizeof p);
    return __stdio_common_vsscanf(0, AT(const char*, s), (size_t)-1, AT(const char*, fmt), NULL, ap);
}

SYSV int x32_sys64_scan_file(P32 f, P32 fmt, P32 slots) {
    const void* p = AT(const void*, slots);
    va_list ap;
    memcpy(&ap, &p, sizeof p);
    return __stdio_common_vfscanf(0, F(f), AT(const char*, fmt), NULL, ap);
}

/* ---- the environment: each variable is copied once. The port doesn't change them ---- */

SYSV P32 x32_getenv(P32 name) {
    typedef struct ENV32 {
        struct ENV32* next;
        P32 value;
        char name[];
    } ENV32;
    static ENV32* known[64];
    static SRWLOCK lock = SRWLOCK_INIT;
    const char* s = AT(const char*, name);
    unsigned h = 0;
    size_t n;
    ENV32* e;
    P32 value;
    for (n = 0; s[n] != 0; n++) {
        h = h * 31u + (unsigned char)s[n];
    }
    AcquireSRWLockExclusive(&lock);
    for (e = known[h & 63]; e != NULL && strcmp(e->name, s) != 0; e = e->next) {
    }
    if (e == NULL && (e = zone_malloc(sizeof *e + n + 1)) != NULL) {
        wchar_t w[256];
        wchar_t* text;
        DWORD room;
        memcpy(e->name, s, n + 1);
        e->value = 0;
        glue_wide(s, w, 256);
        room = GetEnvironmentVariableW(w, NULL, 0);     /* with its final zero; a list of presses goes past 30,000 */
        text = room > 0 ? malloc((size_t)room * sizeof *text) : NULL;
        if (text != NULL && GetEnvironmentVariableW(w, text, room) < room) {
            int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, NULL, 0, NULL, NULL);
            char* v = zone_malloc((size_t)size);
            if (v != NULL) {
                WideCharToMultiByte(CP_UTF8, 0, text, -1, v, size, NULL, NULL);
                e->value = LOW(v);
            }
        }
        free(text);
        e->next = known[h & 63];
        known[h & 63] = e;
    }
    value = e != NULL ? e->value : 0;
    ReleaseSRWLockExclusive(&lock);
    return value;
}

/* ---- time ---- */

typedef struct {
    int64_t sec;
    int32_t nsec, pad;
} TIME32;

SYSV long long x32_time(P32 t) {
    long long v = _time64(NULL);
    if (t != 0) {
        *AT(int64_t*, t) = v;
    }
    return v;
}

static P32 date(P32 t, int local) {
    static struct tm kept[8];       /* struct tm is the same on both sides: nine ints */
    static LONG turn;
    struct tm* o = &kept[InterlockedIncrement(&turn) & 7];
    __time64_t v = *AT(int64_t*, t);
    return (local ? _localtime64_s(o, &v) : _gmtime64_s(o, &v)) == 0 ? LOW(o) : 0;
}

SYSV P32 x32_localtime(P32 t) { return date(t, 1); }
SYSV P32 x32_gmtime(P32 t) { return date(t, 0); }
SYSV long long x32_mktime(P32 tm) { return _mktime64(AT(struct tm*, tm)); }
SYSV size_t x32_strftime(P32 s, size_t n, P32 fmt, P32 tm) {
    return strftime(AT(char*, s), n, AT(const char*, fmt), AT(const struct tm*, tm));
}
SYSV long x32_clock(void) { return clock(); }

SYSV int x32_clock_gettime(int id, P32 out) {
    TIME32* t = AT(TIME32*, out);
    if (id == 0) {                          /* CLOCK_REALTIME */
        FILETIME f;
        unsigned long long v;
        GetSystemTimePreciseAsFileTime(&f);
        v = ((unsigned long long)f.dwHighDateTime << 32 | f.dwLowDateTime) - 116444736000000000ull;
        t->sec = (int64_t)(v / 10000000u), t->nsec = (int32_t)(v % 10000000u) * 100;
    } else {
        static LARGE_INTEGER hz;
        LARGE_INTEGER c;
        if (hz.QuadPart == 0) {
            QueryPerformanceFrequency(&hz);
        }
        QueryPerformanceCounter(&c);
        t->sec = c.QuadPart / hz.QuadPart;
        t->nsec = (int32_t)(c.QuadPart % hz.QuadPart * 1000000000ll / hz.QuadPart);
    }
    return 0;
}

SYSV int x32_nanosleep(P32 want, P32 left) {
    static DWORD slot = TLS_OUT_OF_INDEXES;
    const TIME32* t = AT(const TIME32*, want);
    long long units = t->sec * 10000000ll + (t->nsec + 99) / 100;
    LARGE_INTEGER due;
    HANDLE h;
    (void)left;
    if (units <= 0) {
        SwitchToThread();
        return 0;
    }
    if (slot == TLS_OUT_OF_INDEXES) {
        slot = TlsAlloc();
    }
    h = TlsGetValue(slot);
    if (h == NULL) {
        h = CreateWaitableTimerExW(NULL, NULL, 2 /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
        TlsSetValue(slot, h);
    }
    due.QuadPart = -units;
    if (h != NULL && SetWaitableTimerEx(h, &due, 0, NULL, NULL, NULL, 0)) {
        WaitForSingleObject(h, INFINITE);
    } else {
        Sleep((DWORD)((units + 9999) / 10000));
    }
    return 0;
}

/* ---- threads ---- */

typedef struct {
    HANDLE h;
    P32 fn, arg, result;
} THREAD32;

static DWORD WINAPI thread_main(LPVOID p) {
    THREAD32* t = p;
    t->result = (P32)call32(t->fn, t->arg, 0, 0, 0);
    return 0;
}

SYSV int x32_pthread_create(P32 out, P32 attr, P32 fn, P32 arg) {
    THREAD32* t = zone_calloc(1, sizeof *t);
    (void)attr;
    if (t == NULL) {
        return EAGAIN;
    }
    t->fn = fn, t->arg = arg;
    *AT(uint32_t*, out) = LOW(t);
    t->h = CreateThread(NULL, 0, thread_main, t, 0, NULL);
    if (t->h == NULL) {
        zone_free(t);
        return EAGAIN;
    }
    return 0;
}

SYSV int x32_pthread_join(uint32_t id, P32 result) {
    THREAD32* t = AT(THREAD32*, id);
    WaitForSingleObject(t->h, INFINITE);
    CloseHandle(t->h);
    if (result != 0) {
        *AT(P32*, result) = t->result;
    }
    zone_free(t);
    return 0;
}

SYSV int x32_pthread_mutex_lock(P32 m) { AcquireSRWLockExclusive(AT(PSRWLOCK, m)); return 0; }
SYSV int x32_pthread_mutex_trylock(P32 m) { return TryAcquireSRWLockExclusive(AT(PSRWLOCK, m)) ? 0 : EBUSY; }
SYSV int x32_pthread_mutex_unlock(P32 m) { ReleaseSRWLockExclusive(AT(PSRWLOCK, m)); return 0; }

SYSV int x32_sem_init(P32 s, int shared, unsigned value) {
    HANDLE h = CreateSemaphoreExW(NULL, (LONG)value, 0x7FFFFFFF, NULL, 0, SEMAPHORE_ALL_ACCESS);
    (void)shared;
    *AT(HANDLE*, s) = h;
    return h != NULL ? 0 : -1;
}

SYSV int x32_sem_destroy(P32 s) { return CloseHandle(*AT(HANDLE*, s)) ? 0 : -1; }
SYSV int x32_sem_wait(P32 s) { return WaitForSingleObject(*AT(HANDLE*, s), INFINITE) == WAIT_OBJECT_0 ? 0 : -1; }
SYSV int x32_sem_post(P32 s) { return ReleaseSemaphore(*AT(HANDLE*, s), 1, NULL) ? 0 : -1; }

/* ---- leaving ---- */

static P32 at_exit[64];
static int n_at_exit;

static void __cdecl run_at_exit(void) {
    while (n_at_exit > 0) {
        call32(at_exit[--n_at_exit], 0, 0, 0, 0);
    }
}

SYSV int x32_atexit(P32 fn) {
    if (n_at_exit == (int)(sizeof at_exit / sizeof at_exit[0])) {
        return -1;
    }
    if (n_at_exit == 0) {
        static int once;
        if (!once) {
            once = 1;
            atexit(run_at_exit);
        }
    }
    at_exit[n_at_exit++] = fn;
    return 0;
}

SYSV void x32_exit(int code) { exit(code); }

/* the port's signals (main_sdl.c) are for its crash report: here glue_mem.c writes it */
SYSV P32 x32_signal(int sig, P32 fn) {
    static P32 kept[32];
    P32 was = sig >= 0 && sig < 32 ? kept[sig] : 0;
    if (sig >= 0 && sig < 32) {
        kept[sig] = fn;
    }
    return was;
}

SYSV int x32_raise(int sig) {
    glue_log("raise(%d)", sig);
    abort();
}

/* what GCC and the linker put in the x32 object on their own */
SYSV void x32___main(void) {}
void x32__pei386_runtime_relocator(void) {}

void glue_crt_start(void) {
    std_file[0].f = stdin, std_file[1].f = stdout, std_file[2].f = stderr;
    x32_stdin32 = LOW(&std_file[0]);
    x32_stdout32 = LOW(&std_file[1]);
    x32_stderr32 = LOW(&std_file[2]);
}
