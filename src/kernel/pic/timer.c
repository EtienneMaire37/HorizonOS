#include "cpu/cpu_info.h"
#include "pic/apic.h"
#include <hal/generic_timer.h>
#include <pic/timer.h>
#include <time/time.h>
#include <time/time.h>
#include <cmos/cmos.h>
#include <cpu/tsc.h>
#include <cpu/util.h>
#include <util/vector.h>
#include <multicore/spinlock.h>
#include <debug/out.h>
#include <panic/panic.h>
#include <sys/types.h>

DEFINE_VECTOR(u64, uint64_t)

vector_u64_t tsc_deadlines = vector_u64_init;
bool lapic_timer_tsc_deadline_mode_support = false;
uint64_t target_deadline = 0;

void apic_timer_set_next_deadline(generic_timestamp_t deadline)
{
    if (lapic) mfence();
    ASSUME(!(deadline >> 64));
    if (hal_deadline_method == DM_LAPIC_TSC_DEADLINE)
        wrmsr(IA32_TSC_DEADLINE_MSR, deadline);
    else if (hal_deadline_method == DM_LAPIC_ONE_SHOT)
        lapic_write_initial_count(CPU_INFO.lapic_timer_one_shot_frequency * (deadline - hal_getmonotonic()) / hal_monotonic_getfrequency());
    else
        abort();
}
