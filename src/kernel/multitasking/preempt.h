#pragma once

#include <stdbool.h>
#include <stdint.h>

extern bool preemt_queued;
extern int preemt_disable_depth;

uint32_t disable_preemption();
void enable_preemption(uint32_t flags);

