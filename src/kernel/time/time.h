#pragma once

#include <hal/generic_timer.h>
#include <multicore/spinlock.h>

extern struct timespec current_time;

extern bool tpause_supported;

extern bool time_initialized;

void resolve_time(void);
void ksleep(generic_timestamp_t time);
