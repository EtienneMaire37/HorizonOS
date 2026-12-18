#pragma once

#include <hal/generic_timer.h>
#include <pic/apic.h>

extern bool lapic_timer_tsc_deadline_mode_support;

void apic_timer_set_next_deadline(generic_timestamp_t deadline);
