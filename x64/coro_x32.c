/*
 * coro_x32.c  The game's coroutines in the 64-bit build: the 64-bit layer's own fibers (glue_mem.c), as coro_win32.c uses
 * Windows' in the 32-bit one
 */

#include <stdio.h>
#include <stdlib.h>

#include "coro.h"
#include "sys64.h"

struct coro {
    void* fiber;
    void (*fn)(void*);
    void* arg;
    int owns_fiber;
    unsigned stack_size;
};

static coro* current;

static void entry(void* p) {
    coro* c = p;
    c->fn(c->arg);
    abort();                                            /* a coroutine never returns */
}

static coro* make(void) {
    coro* c = calloc(1, sizeof(coro));
    if (c == NULL) {
        fprintf(stderr, "coro: no memory\n");
        abort();
    }
    return c;
}

static void* fiber_for(coro* c) {
    void* f = sys64_fiber_create(c->stack_size, entry, c);
    if (f == NULL) {
        fprintf(stderr, "coro: no fiber with a %u byte stack\n", c->stack_size);
        abort();
    }
    return f;
}

coro* coro_self(void) {
    if (current == NULL) {
        current = make();
        current->fiber = sys64_fiber_self();
    }
    return current;
}

coro* coro_create(void (*fn)(void*), void* arg, unsigned stack_size) {
    coro* c = make();
    coro_self();
    c->fn = fn;
    c->arg = arg;
    c->stack_size = stack_size;
    c->fiber = fiber_for(c);
    c->owns_fiber = 1;
    return c;
}

/* a fiber can't be rewound: a new one */
void coro_restart(coro* c, void (*fn)(void*), void* arg) {
    if (c != current && c->owns_fiber) {
        sys64_fiber_delete(c->fiber);
        c->fn = fn;
        c->arg = arg;
        c->fiber = fiber_for(c);
    }
}

void coro_delete(coro* c) {
    if (c != NULL && c != current) {
        if (c->owns_fiber) {
            sys64_fiber_delete(c->fiber);
        }
        free(c);
    }
}

void coro_switch(coro* to) {
    coro_self();
    if (to != current) {
        current = to;
        sys64_fiber_switch(to->fiber);
    }
}
