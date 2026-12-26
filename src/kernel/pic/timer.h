#pragma once

#include <hal/generic_timer.h>
#include <pic/apic.h>

void apic_timer_set_next_deadline(generic_timestamp_t deadline);
