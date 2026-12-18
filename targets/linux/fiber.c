// SPDX-License-Identifier: GPL-3.0-or-later
#include "fiber.h"
#include <stdlib.h>
#include <time.h>
#include <ucontext.h>
#include <sys/mman.h>
#include <unistd.h>

struct LinuxFiber {
    ucontext_t ctx;
    void (*start)(void *);
    size_t bytes;
    void *mapping;
};
static _Thread_local struct LinuxFiber root;
static _Thread_local PcFiber current;

void pc_fiber_main_init(void) { current = &root; }
PcFiber pc_fiber_current(void) { return current; }

static void enter(void) {
    current->start(NULL);
    abort(); /* firmware must yield */
}

void pc_fiber_delete(PcFiber f) {
    if (!f || f == current || f == &root)
        abort();
    if (f->mapping)
        munmap(f->mapping, f->bytes);
    free(f);
}

PcFiber pc_fiber_create(size_t commit, size_t reserve, void (*start)(void *)) {
    size_t guard = sysconf(_SC_PAGESIZE);
    if (!start || reserve < commit || reserve < 16384 || reserve > SIZE_MAX - guard)
        return NULL;
    PcFiber f = calloc(1, sizeof *f);
    if (!f)
        return NULL;
    f->bytes = reserve + guard;
    f->mapping = mmap(NULL, f->bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (f->mapping == MAP_FAILED) {
        free(f);
        return NULL;
    }
    if (mprotect(f->mapping, guard, PROT_NONE) || getcontext(&f->ctx)) {
        pc_fiber_delete(f);
        return NULL;
    }
    f->start = start;
    f->ctx.uc_stack.ss_sp = (char *)f->mapping + guard;
    f->ctx.uc_stack.ss_size = reserve;
    f->ctx.uc_stack.ss_flags = 0;
    f->ctx.uc_link = NULL;
    makecontext(&f->ctx, enter, 0);
    return f;
}

void pc_fiber_switch(PcFiber next) {
    PcFiber prev = current;
    current = next;
    if (swapcontext(&prev->ctx, &next->ctx))
        abort();
}

uint64_t pc_fiber_host_time(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t))
        abort();
    return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}
