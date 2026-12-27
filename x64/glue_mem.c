/*
 * glue_mem.c  The memory below 4 GB, the stacks the x32 code runs on, the coroutines, setjmp, the division by zero and
 * the crash report (glue.h)
 */
#include "glue.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char glue_home[1024];

/* ---- what gets written down ---- */

static SRWLOCK log_lock = SRWLOCK_INIT;

static HANDLE file_for_log(const char* name) {
    wchar_t path[1200];
    char full[1200];
    HANDLE h;
    if (name[0] != 0 && name[1] == ':') {
        snprintf(full, sizeof full, "%s", name);
    } else {
        snprintf(full, sizeof full, "%s%s", glue_home, name);
    }
    h = CreateFile2(glue_wide(full, path, 1200), FILE_APPEND_DATA, FILE_SHARE_READ, OPEN_ALWAYS, NULL);
    return h == INVALID_HANDLE_VALUE ? NULL : h;
}

static void append(const char* name, const char* text) {
    HANDLE h = file_for_log(name);
    DWORD wrote;
    if (h != NULL) {
        WriteFile(h, text, (DWORD)strlen(text), &wrote, NULL);
        CloseHandle(h);
    }
}

void glue_log(const char* fmt, ...) {
    char s[1200];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(s, sizeof s - 3, fmt, ap);
    va_end(ap);
    if (n < 0) {
        return;
    }
    strcat(s, "\r\n");
    OutputDebugStringA(s);
    AcquireSRWLockExclusive(&log_lock);
    append("umvc2-64.log", s);
    ReleaseSRWLockExclusive(&log_lock);
}

void glue_fatal(const char* fmt, ...) {
    char s[1200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s, sizeof s, fmt, ap);
    va_end(ap);
    glue_log("%s", s);
    glue_box(s);
    abort();
}

void glue_low_fail(const void* p, const char* who) {
    glue_fatal("%s: the address %p does not fit in 32 bits", who, p);
}

/* ---- the zone: 1 GB set aside at once; the heap grows from the bottom and the stacks have the last 128 MB ---- */

#define ZONE_SIZE ((size_t)1 << 30)
#define STACKS ((size_t)128 << 20)
#define HEAP_MOST (ZONE_SIZE - STACKS)
#define HEAP_STEP ((size_t)4 << 20)
#define RAM_BASE 0x0C000000u        /* NAOMI_RAM_BASE and NAOMI_RAM_SIZE */
#define RAM_SIZE 0x02000000u

static char* zone;
static size_t heap_used, heap_ready;
static SRWLOCK heap_lock = SRWLOCK_INIT;
static int ram_ready;

int glue_zone_open(void) {
    static const uintptr_t places[] = { 0x20000000, 0x30000000, 0x40000000, 0x60000000, 0x80000000, 0xA0000000 };
    size_t i;
    if (zone != NULL) {
        return 1;
    }
    /* the game's RAM first: only one address will do */
    ram_ready = glue_reserve(RAM_BASE, RAM_SIZE) == (void*)(uintptr_t)RAM_BASE;
    for (i = 0; i < sizeof places / sizeof places[0] && zone == NULL; i++) {
        zone = glue_reserve(places[i], ZONE_SIZE);
        if (zone != NULL && (uintptr_t)zone + ZONE_SIZE > 0xF0000000u) {
            zone = NULL;
        }
    }
    return zone != NULL && ram_ready;
}

SYSV int x32_sys64_map_ram(uint32_t base, uint32_t size) {
    return ram_ready && base == RAM_BASE && size <= RAM_SIZE && glue_commit((void*)(uintptr_t)base, size);
}

static void* more_core(ptrdiff_t n) {
    char* p = zone + heap_used;
    if (n == 0) {
        return p;
    }
    if (n < 0 || heap_used + (size_t)n > HEAP_MOST) {
        return (void*)~(size_t)0;
    }
    if (heap_used + (size_t)n > heap_ready) {
        size_t to = (heap_used + (size_t)n + HEAP_STEP - 1) & ~(HEAP_STEP - 1);
        if (!glue_commit(zone + heap_ready, to - heap_ready)) {
            return (void*)~(size_t)0;
        }
        heap_ready = to;
    }
    heap_used += (size_t)n;
    return p;
}

static void heap_broken(void) {
    glue_fatal("the heap is broken: something freed twice, or written past its end");
}

/* dlmalloc 2.8.6, by Doug Lea, in the public domain: SDL's copy (src/stdlib/SDL_malloc.c), put in dlmalloc.inc when this
   is built */
#define USE_LOCKS 0
#define USE_DL_PREFIX 1
#define HAVE_MMAP 0
#define HAVE_MORECORE 1
#define MORECORE more_core
#define MORECORE_CONTIGUOUS 1
#define MORECORE_CANNOT_TRIM 1
#define DEFAULT_GRANULARITY ((size_t)1 << 20)
#define MALLOC_ALIGNMENT ((size_t)16)
#define NO_MALLOC_STATS 1
#define NO_MALLINFO 1
#define MALLOC_FAILURE_ACTION
#define ABORT heap_broken()
#define LACKS_UNISTD_H
#define LACKS_SYS_PARAM_H
#define LACKS_SYS_MMAN_H
#define LACKS_FCNTL_H
#define LACKS_SCHED_H
#define malloc_getpagesize ((size_t)4096)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"
#undef WIN32
#include "dlmalloc.inc"
#pragma GCC diagnostic pop
#define WIN32 1

void* zone_malloc(size_t n) {
    void* p;
    AcquireSRWLockExclusive(&heap_lock);
    p = dlmalloc(n);
    ReleaseSRWLockExclusive(&heap_lock);
    return p;
}

void* zone_calloc(size_t n, size_t size) {
    void* p;
    if (size != 0 && n > ZONE_SIZE / size) {
        return NULL;
    }
    p = zone_malloc(n * size);
    if (p != NULL) {
        memset(p, 0, n * size);
    }
    return p;
}

void* zone_realloc(void* p, size_t n) {
    void* q;
    AcquireSRWLockExclusive(&heap_lock);
    q = dlrealloc(p, n);
    ReleaseSRWLockExclusive(&heap_lock);
    return q;
}

void zone_free(void* p) {
    if (p != NULL) {
        AcquireSRWLockExclusive(&heap_lock);
        dlfree(p);
        ReleaseSRWLockExclusive(&heap_lock);
    }
}

SYSV P32 x32_malloc(size_t n) { return LOW(zone_malloc(n)); }
SYSV P32 x32_calloc(size_t n, size_t size) { return LOW(zone_calloc(n, size)); }
SYSV P32 x32_realloc(P32 p, size_t n) { return LOW(zone_realloc(AT(void*, p), n)); }
SYSV void x32_free(P32 p) { zone_free(AT(void*, p)); }
SYSV P32 x32_SDL_malloc(size_t n) { return LOW(zone_malloc(n)); }
SYSV void x32_SDL_free(P32 p) { zone_free(AT(void*, p)); }

/* the libraries' own strings (names of controllers, of errors...) live in their DLLs, above 4 GB: each one is copied
   once */
P32 zone_string(const char* s) {
    typedef struct TEXT32 {
        struct TEXT32* next;
        uint32_t hash;
        char text[];
    } TEXT32;
    static TEXT32* table[256];
    static SRWLOCK lock = SRWLOCK_INIT;
    uint32_t h = 2166136261u;
    size_t n;
    TEXT32* t;
    if (s == NULL || ((uintptr_t)s >> 32) == 0) {
        return (P32)(uintptr_t)s;
    }
    for (n = 0; s[n] != 0; n++) {
        h = (h ^ (unsigned char)s[n]) * 16777619u;
    }
    AcquireSRWLockExclusive(&lock);
    for (t = table[h & 255]; t != NULL && (t->hash != h || strcmp(t->text, s) != 0); t = t->next) {
    }
    if (t == NULL && (t = zone_malloc(sizeof *t + n + 1)) != NULL) {
        t->hash = h;
        memcpy(t->text, s, n + 1);
        t->next = table[h & 255];
        table[h & 255] = t;
    }
    ReleaseSRWLockExclusive(&lock);
    return t != NULL ? LOW(t->text) : 0;
}

/* ---- the stacks: pieces of 64 KB from the end of the zone, the first of each not committed, as a guard ---- */

#define UNIT ((size_t)64 << 10)
#define UNITS (STACKS / UNIT)

typedef struct {
    char *base, *top;
    int first, units;
} STACK32;

static unsigned char unit_used[UNITS];
static SRWLOCK stack_lock = SRWLOCK_INIT;

static int stack_make(STACK32* s, size_t size) {
    int units = (int)((size + UNIT - 1) / UNIT) + 1, i, run = 0;
    memset(s, 0, sizeof *s);
    AcquireSRWLockExclusive(&stack_lock);
    for (i = 0; i < (int)UNITS && run < units; i++) {
        run = unit_used[i] ? 0 : run + 1;
    }
    if (run == units) {
        s->first = i - units, s->units = units;
        memset(unit_used + s->first, 1, (size_t)units);
    }
    ReleaseSRWLockExclusive(&stack_lock);
    if (run < units) {
        return 0;
    }
    s->base = zone + HEAP_MOST + (size_t)(s->first + 1) * UNIT;
    s->top = s->base + (size_t)(units - 1) * UNIT;
    if (!glue_commit(s->base, (size_t)(s->top - s->base))) {
        AcquireSRWLockExclusive(&stack_lock);
        memset(unit_used + s->first, 0, (size_t)units);
        ReleaseSRWLockExclusive(&stack_lock);
        s->base = NULL;
        return 0;
    }
    return 1;
}

static void stack_drop(STACK32* s) {
    if (s->base != NULL) {
        glue_release(s->base, (size_t)(s->top - s->base));
        AcquireSRWLockExclusive(&stack_lock);
        memset(unit_used + s->first, 0, (size_t)s->units);
        ReleaseSRWLockExclusive(&stack_lock);
        s->base = NULL;
    }
}

/* fn(arg) on another stack, with the thread's StackBase, StackLimit and DeallocationStack kept right: Windows looks at
   them when it handles an exception and when it checks the big frames */
void glue_switch_stack(void (*fn)(void*), void* arg, void* top, void* base);
__asm__(".text\n"
        ".globl glue_switch_stack\n"
        ".def glue_switch_stack; .scl 2; .type 32; .endef\n"
        ".seh_proc glue_switch_stack\n"
        "glue_switch_stack:\n"
        "    pushq %rbp\n"
        "    .seh_pushreg %rbp\n"
        "    pushq %rbx\n"
        "    .seh_pushreg %rbx\n"
        "    pushq %rsi\n"
        "    .seh_pushreg %rsi\n"
        "    pushq %rdi\n"
        "    .seh_pushreg %rdi\n"
        "    subq $40, %rsp\n"
        "    .seh_stackalloc 40\n"
        "    movq %rsp, %rbp\n"
        "    .seh_setframe %rbp, 0\n"
        "    .seh_endprologue\n"
        "    movq %gs:0x08, %rbx\n"
        "    movq %gs:0x10, %rsi\n"
        "    movq %gs:0x1478, %rdi\n"
        "    movq %r8, %rsp\n"
        "    movq %r8, %gs:0x08\n"
        "    movq %r9, %gs:0x10\n"
        "    movq %r9, %gs:0x1478\n"
        "    subq $32, %rsp\n"
        "    movq %rcx, %rax\n"
        "    movq %rdx, %rcx\n"
        "    callq *%rax\n"
        "    movq %rbp, %rsp\n"
        "    movq %rdi, %gs:0x1478\n"
        "    movq %rsi, %gs:0x10\n"
        "    movq %rbx, %gs:0x08\n"
        "    addq $40, %rsp\n"
        "    popq %rdi\n"
        "    popq %rsi\n"
        "    popq %rbx\n"
        "    popq %rbp\n"
        "    retq\n"
        ".seh_endproc\n");

void glue_on_low_stack(void (*fn)(void*), void* arg, size_t size) {
    STACK32 s;
    if (!stack_make(&s, size)) {
        glue_fatal("no room for a stack of %lu KB", (unsigned long)(size >> 10));
    }
    glue_switch_stack(fn, arg, s.top - 64, s.base);
    stack_drop(&s);
}

typedef struct {
    P32 fn;
    uint64_t a, b, c, d, result;
} CALL32;

static void call_now(void* p) {
    typedef SYSV uint64_t (*FN)(uint64_t, uint64_t, uint64_t, uint64_t);
    CALL32* c = p;
    c->result = AT(FN, c->fn)(c->a, c->b, c->c, c->d);
}

static DWORD own_stack = FLS_OUT_OF_INDEXES;    /* the low stack of each thread not ours that has called */

static void WINAPI own_stack_drop(void* p) {
    STACK32* s = p;
    if (s != NULL) {
        stack_drop(s);
        zone_free(s);
    }
}

uint64_t call32(P32 fn, uint64_t a, uint64_t b, uint64_t c, uint64_t d) {
    CALL32 call = { fn, a, b, c, d, 0 };
    STACK32* s;
    /* already on one of ours. Being below 4 GB isn't enough: Windows' own grow page by page, and the x32 code doesn't
       touch them one by one */
    if ((uintptr_t)&call - (uintptr_t)zone < ZONE_SIZE) {
        call_now(&call);
        return call.result;
    }
    s = FlsGetValue(own_stack);
    if (s == NULL) {
        s = zone_malloc(sizeof *s);
        if (s == NULL || !stack_make(s, (size_t)2 << 20)) {
            glue_fatal("no room for a thread's stack");
        }
        FlsSetValue(own_stack, s);
    }
    glue_switch_stack(call_now, &call, s->top - 64, s->base);
    return call.result;
}

/* ---- the game's coroutines: the same change, with no way back (coro_x32.c) ---- */

typedef struct {
    uint64_t rsp, high, low, whole;         /* the last three, the thread's in Windows */
    STACK32 stack;
} FIBER32;

FIBER32* glue_fiber_now;                    /* used by the assembly below */

__asm__(".text\n"
        ".globl x32_sys64_fiber_switch\n"
        "x32_sys64_fiber_switch:\n"
        "    pushq %rbp\n"
        "    pushq %rbx\n"
        "    pushq %r12\n"
        "    pushq %r13\n"
        "    pushq %r14\n"
        "    pushq %r15\n"
        "    subq $8, %rsp\n"
        "    stmxcsr (%rsp)\n"
        "    fnstcw 4(%rsp)\n"
        "    movl %edi, %edi\n"
        "    movq glue_fiber_now(%rip), %rax\n"
        "    movq %rsp, 0(%rax)\n"
        "    movq %gs:0x08, %rcx\n"
        "    movq %rcx, 8(%rax)\n"
        "    movq %gs:0x10, %rcx\n"
        "    movq %rcx, 16(%rax)\n"
        "    movq %gs:0x1478, %rcx\n"
        "    movq %rcx, 24(%rax)\n"
        "    movq %rdi, glue_fiber_now(%rip)\n"
        "    movq 0(%rdi), %rsp\n"
        "    movq 8(%rdi), %rcx\n"
        "    movq %rcx, %gs:0x08\n"
        "    movq 16(%rdi), %rcx\n"
        "    movq %rcx, %gs:0x10\n"
        "    movq 24(%rdi), %rcx\n"
        "    movq %rcx, %gs:0x1478\n"
        "    ldmxcsr (%rsp)\n"
        "    fldcw 4(%rsp)\n"
        "    addq $8, %rsp\n"
        "    popq %r15\n"
        "    popq %r14\n"
        "    popq %r13\n"
        "    popq %r12\n"
        "    popq %rbx\n"
        "    popq %rbp\n"
        "    retq\n"
        "glue_fiber_begin:\n"               /* r12: the function; r13: its argument */
        "    movq %r13, %rdi\n"
        "    jmpq *%r12\n");
extern char glue_fiber_begin[];

SYSV P32 x32_sys64_fiber_self(void) {
    if (glue_fiber_now == NULL) {
        glue_fiber_now = zone_calloc(1, sizeof *glue_fiber_now);
    }
    return LOW(glue_fiber_now);
}

SYSV P32 x32_sys64_fiber_create(uint32_t size, P32 fn, P32 arg) {
    FIBER32* f = zone_calloc(1, sizeof *f);
    uint64_t* p;
    unsigned mxcsr;
    unsigned short cw;
    /* on top of what the game asks for, room for what Windows and the video drivers spend below it */
    if (f == NULL || !stack_make(&f->stack, size + ((size_t)1 << 20))) {
        zone_free(f);
        return 0;
    }
    __asm__ volatile("stmxcsr %0\n\tfnstcw %1" : "=m"(mxcsr), "=m"(cw));
    p = (uint64_t*)f->stack.top;
    *--p = 0;                               /* the function's return, which never happens; it leaves the stack aligned */
    *--p = (uint64_t)(uintptr_t)glue_fiber_begin;
    *--p = 0;                               /* rbp */
    *--p = 0;                               /* rbx */
    *--p = fn;                              /* r12 */
    *--p = arg;                             /* r13 */
    *--p = 0;                               /* r14 */
    *--p = 0;                               /* r15 */
    *--p = (uint64_t)cw << 32 | mxcsr;
    f->rsp = (uint64_t)(uintptr_t)p;
    f->high = (uint64_t)(uintptr_t)f->stack.top;
    f->low = f->whole = (uint64_t)(uintptr_t)f->stack.base;
    return LOW(f);
}

SYSV void x32_sys64_fiber_delete(P32 p) {
    FIBER32* f = AT(FIBER32*, p);
    if (f != NULL && f != glue_fiber_now) {
        stack_drop(&f->stack);
        zone_free(f);
    }
}

/* ---- setjmp and longjmp with the x32 side's convention (include/setjmp.h) ---- */

__asm__(".text\n"
        ".globl x32_setjmp\n"
        "x32_setjmp:\n"
        "    movl %edi, %edi\n"
        "    movq %rbx, 0(%rdi)\n"
        "    movq %rbp, 8(%rdi)\n"
        "    movq %r12, 16(%rdi)\n"
        "    movq %r13, 24(%rdi)\n"
        "    movq %r14, 32(%rdi)\n"
        "    movq %r15, 40(%rdi)\n"
        "    leaq 8(%rsp), %rdx\n"
        "    movq %rdx, 48(%rdi)\n"
        "    movq (%rsp), %rdx\n"
        "    movq %rdx, 56(%rdi)\n"
        "    xorl %eax, %eax\n"
        "    retq\n"
        ".globl x32_longjmp\n"
        "x32_longjmp:\n"
        "    movl %edi, %edi\n"
        "    movl %esi, %eax\n"
        "    testl %eax, %eax\n"
        "    jnz 1f\n"
        "    incl %eax\n"
        "1:\n"
        "    movq 0(%rdi), %rbx\n"
        "    movq 8(%rdi), %rbp\n"
        "    movq 16(%rdi), %r12\n"
        "    movq 24(%rdi), %r13\n"
        "    movq 32(%rdi), %r14\n"
        "    movq 40(%rdi), %r15\n"
        "    movq 48(%rdi), %rsp\n"
        "    jmpq *56(%rdi)\n");

/* ---- the faults ---- */

static const unsigned char *image_lo, *image_hi;
static char crash_file[1100] = "umvc2-crash.txt";
static HANDLE game_thread;

static void image_find(void) {
    const unsigned char* base = (const unsigned char*)GetModuleHandleW(NULL);
    const IMAGE_NT_HEADERS* nt = (const IMAGE_NT_HEADERS*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew);
    image_lo = base;
    image_hi = base + nt->OptionalHeader.SizeOfImage;
}

SYSV void x32_sys64_image_span(P32 lo, P32 hi) {
    *AT(uint32_t*, lo) = LOW(image_lo);
    *AT(uint32_t*, hi) = LOW(image_hi);
}

/* a division by zero gives a quotient and a remainder of 0, as the console's own code does (sys/divzero_win32.c, with the
   64-bit prefixes) */
static int divide_by_zero(CONTEXT* c) {
    const unsigned char* p = (const unsigned char*)c->Rip;
    int half = 0, wide = 0, len = 0, byte_op, mod, rm;
    if (p < image_lo || p >= image_hi) {
        return 0;
    }
    while (p[len] == 0x66 || p[len] == 0x67 || p[len] == 0x2E || p[len] == 0x3E || p[len] == 0x26 || p[len] == 0x36 ||
           p[len] == 0x64 || p[len] == 0x65) {
        half |= p[len] == 0x66;
        len++;
    }
    if ((p[len] & 0xF0) == 0x40) {
        wide = (p[len] & 8) != 0;
        len++;
    }
    if (p[len] != 0xF6 && p[len] != 0xF7) {
        return 0;
    }
    byte_op = p[len] == 0xF6;
    if (((p[len + 1] >> 3) & 7) < 6) {
        return 0;
    }
    mod = p[len + 1] >> 6;
    rm = p[len + 1] & 7;
    len += 2;
    if (mod != 3) {
        if (rm == 4) {
            unsigned char sib = p[len++];
            if (mod == 0 && (sib & 7) == 5) {
                len += 4;
            }
        }
        if (mod == 1) {
            len += 1;
        } else if (mod == 2 || (mod == 0 && rm == 5)) {
            len += 4;
        }
    }
    if (byte_op) {
        c->Rax &= ~(DWORD64)0xFFFF;         /* AL the quotient, AH the remainder */
    } else if (half && !wide) {
        c->Rax &= ~(DWORD64)0xFFFF;
        c->Rdx &= ~(DWORD64)0xFFFF;
    } else {
        c->Rax = c->Rdx = 0;
    }
    c->Rip += (DWORD64)len;
    return 1;
}

static int readable(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION m;
    uintptr_t a = (uintptr_t)p;
    if (a < 0x10000 || VirtualQuery(p, &m, sizeof m) == 0 || m.State != MEM_COMMIT ||
        (m.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) {
        return 0;
    }
    return a + n <= (uintptr_t)m.BaseAddress + m.RegionSize;
}

static const char* place(uintptr_t a, char* buf, size_t size) {
    HMODULE m = NULL;
    wchar_t path[MAX_PATH];
    char name[MAX_PATH] = "?";
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCWSTR)a, &m) && GetModuleFileNameW(m, path, MAX_PATH) > 0) {
        const wchar_t* slash = wcsrchr(path, L'\\');
        WideCharToMultiByte(CP_UTF8, 0, slash != NULL ? slash + 1 : path, -1, name, sizeof name, NULL, NULL);
    }
    snprintf(buf, size, "%s+%llx", name, (unsigned long long)(a - (uintptr_t)m));
    return buf;
}

/* the frames of c. The tables this program carries say where each function's caller is, and one with none is a leaf: its
   caller is the word at the top. But GCC writes no tables for functions of the x32 side's calling convention: from one of
   them on, what a call left in the stack is looked for, and it may be of a call already over (MAYBE). It asks for no memory
   and no names: there may be a thread stopped */
#define FRAMES 48
#define MAYBE ((uintptr_t)1 << 63)

/* a call of this program's ends at p: E8 and where to, or FF /2 with what its operand takes */
static int after_call(uintptr_t a) {
    const unsigned char* p = (const unsigned char*)a;
    MEMORY_BASIC_INFORMATION m;
    int n;
    if (p < image_lo + 8 || p >= image_hi || VirtualQuery(p, &m, sizeof m) == 0 || (m.Protect & 0xF0) == 0 ||
        (uintptr_t)m.BaseAddress + 8 > a) {
        return 0;
    }
    if (p[-5] == 0xE8) {
        int32_t to;
        memcpy(&to, p - 4, 4);
        if (p + to >= image_lo && p + to < image_hi) {
            return 1;
        }
    }
    for (n = 2; n < 8; n++) {
        if (p[-n] == 0xFF && ((p[1 - n] >> 3) & 7) == 2) {
            return 1;
        }
    }
    return 0;
}

/* c as the first call found up its stack would have it on returning; 0 if there is none */
static int back_to_call(CONTEXT* c) {
    MEMORY_BASIC_INFORMATION m;
    uintptr_t at = ((uintptr_t)c->Rsp + 7) & ~(uintptr_t)7, end;
    if (!readable((void*)at, 8) || VirtualQuery((void*)at, &m, sizeof m) == 0) {
        return 0;
    }
    for (end = (uintptr_t)m.BaseAddress + m.RegionSize; at + 8 <= end; at += 8) {
        if (after_call(*(uintptr_t*)at)) {
            c->Rip = *(DWORD64*)at;
            c->Rsp = at + 8;
            return 1;
        }
    }
    return 0;
}

static int walk(CONTEXT c, uintptr_t* at) {
    int i, sure = 1;
    for (i = 0; i < FRAMES && c.Rip != 0; i++) {
        DWORD64 base = 0, frame = 0;
        PVOID data = NULL;
        PRUNTIME_FUNCTION f = sure ? RtlLookupFunctionEntry(c.Rip, &base, NULL) : NULL;
        at[i] = (uintptr_t)c.Rip | (sure ? 0 : MAYBE);
        if (f != NULL) {
            RtlVirtualUnwind(0, base, c.Rip, f, &c, &data, &frame, NULL);
        } else if (c.Rip >= (uintptr_t)image_lo && c.Rip < (uintptr_t)image_hi) {
            sure = 0;           /* and so on up: the tables count on registers nobody has put back */
            if (!back_to_call(&c)) {
                return i + 1;
            }
        } else {
            if (!readable((void*)c.Rsp, 8)) {
                return i + 1;
            }
            c.Rip = *(DWORD64*)c.Rsp;
            c.Rsp += 8;
        }
        if (!readable((void*)c.Rsp, 8)) {
            return i + 1;
        }
    }
    return i;
}

static void say_frames(const uintptr_t* at, int n, char* out, size_t size) {
    size_t len = 0;
    int i;
    out[0] = 0;
    for (i = 0; i < n && len + 320 < size; i++) {
        char where[300];
        len += (size_t)snprintf(out + len, size - len, "  %s %s\r\n",
                                i == 0 ? "at" : at[i] & MAYBE ? "maybe from" : "from",
                                place(at[i] & ~MAYBE, where, sizeof where));
    }
}

static void crash_note(const char* what, const CONTEXT* c) {
    static char text[16384], frames[12288];
    uintptr_t at[FRAMES];
    SYSTEMTIME t;
    GetLocalTime(&t);
    say_frames(at, walk(*c, at), frames, sizeof frames);
    snprintf(text, sizeof text,
             "==== %04d-%02d-%02d %02d:%02d:%02d, version " UMVC2_VERSION " (64 bits): %s, thread %lu%s\r\n"
             "  rax %llx rbx %llx rcx %llx rdx %llx rsi %llx rdi %llx rbp %llx rsp %llx\r\n"
             "  r8 %llx r9 %llx r10 %llx r11 %llx r12 %llx r13 %llx r14 %llx r15 %llx\r\n%s\r\n",
             t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, what, GetCurrentThreadId(),
             game_thread != NULL && GetThreadId(game_thread) == GetCurrentThreadId() ? ", the game's" : "",
             c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsi, c->Rdi, c->Rbp, c->Rsp, c->R8, c->R9, c->R10, c->R11, c->R12,
             c->R13, c->R14, c->R15, frames);
    OutputDebugStringA(text);
    if (crash_file[0] != 0) {
        append(crash_file, text);
    }
}

static LONG crash_told;

static void crash_tell(EXCEPTION_POINTERS* e) {
    const EXCEPTION_RECORD* r = e->ExceptionRecord;
    char what[200];
    if (InterlockedExchange(&crash_told, 1) != 0) {
        return;
    }
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2) {
        snprintf(what, sizeof what, "%s address %llx",
                 r->ExceptionInformation[0] == 0 ? "reading" : r->ExceptionInformation[0] == 8 ? "running" : "writing",
                 (unsigned long long)r->ExceptionInformation[1]);
    } else {
        snprintf(what, sizeof what, "exception %08lx", r->ExceptionCode);
    }
    crash_note(what, e->ContextRecord);
}

/* the one nobody handled: the process doesn't come back from here */
static LONG WINAPI on_unhandled(EXCEPTION_POINTERS* e) {
    crash_tell(e);
    return EXCEPTION_CONTINUE_SEARCH;
}

static LONG CALLBACK on_fault(EXCEPTION_POINTERS* e) {
    const EXCEPTION_RECORD* r = e->ExceptionRecord;
    uintptr_t a = (uintptr_t)r->ExceptionAddress;
    if (r->ExceptionCode == EXCEPTION_INT_DIVIDE_BY_ZERO && divide_by_zero(e->ContextRecord)) {
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    /* a fault inside the program, or on jumping to an address that is nobody's: the ones inside the system's libraries
       may be their own, and handled */
    if ((r->ExceptionCode != EXCEPTION_ACCESS_VIOLATION && r->ExceptionCode != EXCEPTION_ILLEGAL_INSTRUCTION &&
         r->ExceptionCode != EXCEPTION_PRIV_INSTRUCTION && r->ExceptionCode != EXCEPTION_INT_DIVIDE_BY_ZERO &&
         r->ExceptionCode != EXCEPTION_INT_OVERFLOW && r->ExceptionCode != EXCEPTION_DATATYPE_MISALIGNMENT &&
         r->ExceptionCode != EXCEPTION_STACK_OVERFLOW) ||
        ((a < (uintptr_t)image_lo || a >= (uintptr_t)image_hi) && a >> 32)) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    crash_tell(e);
    return EXCEPTION_CONTINUE_SEARCH;
}

void glue_faults(void) {
    typedef PVOID(WINAPI * ADD)(ULONG, PVECTORED_EXCEPTION_HANDLER);
    ADD add = (ADD)glue_kernel("AddVectoredExceptionHandler");
    image_find();
    own_stack = FlsAlloc(own_stack_drop);
    SetUnhandledExceptionFilter(on_unhandled);
    if (add == NULL || add(1, on_fault) == NULL) {
        glue_log("no vectored handler: a division by zero will stop the game");
    }
}

/* the port's host_divzero_install: the handler is there from the start */
SYSV void x32_host_divzero_install(void) {
}

SYSV void x32_abort(void) {
    CONTEXT c;
    RtlCaptureContext(&c);
    crash_note("abort", &c);
    abort();
}

SYSV void x32_sys64_watch_thread(P32 path) {
    snprintf(crash_file, sizeof crash_file, "%s", AT(const char*, path));
    if (game_thread == NULL) {
        DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &game_thread, 0, FALSE,
                        DUPLICATE_SAME_ACCESS);
    }
}

/* the game's thread stopped for a moment while its stack is walked; the names are looked up once it runs again */
SYSV void x32_sys64_thread_stack(P32 out, size_t size) {
    typedef DWORD(WINAPI * HOLD)(HANDLE);
    typedef BOOL(WINAPI * GET)(HANDLE, LPCONTEXT);
    HOLD hold = (HOLD)glue_kernel("SuspendThread"), go = (HOLD)glue_kernel("ResumeThread");
    GET get = (GET)glue_kernel("GetThreadContext");
    static union {
        CONTEXT c;
        char room[sizeof(CONTEXT) + 16];
    } u __attribute__((aligned(16)));
    char* text = AT(char*, out);
    uintptr_t at[FRAMES];
    int ok, n;
    snprintf(text, size, "  (its place could not be read)");
    if (game_thread == NULL || hold == NULL || go == NULL || get == NULL || hold(game_thread) == (DWORD)-1) {
        return;
    }
    memset(&u.c, 0, sizeof u.c);
    u.c.ContextFlags = CONTEXT_FULL;
    ok = get(game_thread, &u.c);
    n = ok ? walk(u.c, at) : 0;         /* with the thread stopped: the stack would change */
    go(game_thread);
    if (ok) {
        say_frames(at, n, text, size);
    }
}
