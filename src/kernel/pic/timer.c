#include <cpu/cpu_info.h>
#include <pic/apic.h>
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

void apic_timer_set_next_deadline(generic_timestamp_t deadline)
{
    ASSUME(!(deadline >> 64));
    if (hal_deadline_method == DM_LAPIC_TSC_DEADLINE)
        wrmsr(IA32_TSC_DEADLINE_MSR, deadline);
    else if (hal_deadline_method == DM_LAPIC_ONE_SHOT)
    {
        generic_timestamp_t monotonic = hal_getmonotonic();
        if (monotonic >= deadline)
        // send an interrupt immediately
            lapic_write_initial_count(1);
        else
        {
            // Use a 128 bit type to fix overflow bugs
            generic_timestamp_t offset = deadline - monotonic;
            uint64_t count = CPU_INFO.lapic_timer_one_shot_frequency * offset / hal_monotonic_getfrequency();
            if (count == 0) count = 1;
            lapic_write_initial_count(count);
        }
    }
    else
        abort();
}
