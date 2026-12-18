#pragma once

#include <hal/generic_timer.h>
#include <multicore/spinlock.h>

extern struct timespec current_time;

// TODO: ASAP: Move all these to a per cpu structure (probably at gs base)
extern bool tpause_supported;

extern bool time_initialized;

void resolve_time(void);
void ksleep(generic_timestamp_t time);
