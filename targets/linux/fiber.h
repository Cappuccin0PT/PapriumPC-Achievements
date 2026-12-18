// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>

#define PC_FIBER_CALL
typedef struct LinuxFiber *PcFiber;
void pc_fiber_main_init(void);
PcFiber pc_fiber_current(void);
PcFiber pc_fiber_create(size_t commit, size_t reserve, void (*start)(void *));
void pc_fiber_switch(PcFiber next);
void pc_fiber_delete(PcFiber f);
uint64_t pc_fiber_host_time(void); /* nanoseconds */
