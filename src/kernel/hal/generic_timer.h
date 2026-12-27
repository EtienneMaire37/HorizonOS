#pragma once

#include <stdbool.h>
#include <int/int.h>

_Static_assert(__SIZEOF_INT128__ == 16, "Toolchain doesn't support 128bit integers");
typedef unsigned __int128 generic_timestamp_t;
typedef enum
{
    DM_NONE,
    DM_LAPIC_TSC_DEADLINE,
    DM_LAPIC_ONE_SHOT,
    DM_HPET,
    DM_RTC,
    DM_PIT
} generic_timer_deadline_method_t;

extern volatile generic_timestamp_t last_timestamp, timestamp_remainder;
extern generic_timer_deadline_method_t hal_deadline_method;

#define GENERIC_TIMER_INT APIC_TIMER_INT

#define TIMESTAMP_INFINITE ((generic_timestamp_t)-1)

bool hal_timers_initialized(void);
generic_timestamp_t hal_getmonotonic(void);
uint64_t hal_monotonic_getfrequency(void);
uint64_t __attribute__((const)) generic_timestamp_to_nanoseconds(generic_timestamp_t time);
generic_timestamp_t __attribute__((const)) nanoseconds_to_generic_timestamp(uint64_t nanos);
uint64_t __attribute__((const)) generic_timestamp_to_milliseconds(generic_timestamp_t time);
generic_timestamp_t __attribute__((const)) milliseconds_to_generic_timestamp(uint64_t millis);


void hal_timer_init(void);
void hal_timer_add_new_deadline(generic_timestamp_t absolute_timestamp);
void hal_timer_handle_irq(void);
void ___hal_timer_set_next_deadline(generic_timestamp_t deadline);
