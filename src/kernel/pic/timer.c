#include <hal/generic_timer.h>
#include <pic/timer.h>
#include <time/time.h>
#include <time/ktime.h>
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
    wrmsr(IA32_TSC_DEADLINE_MSR, deadline);
}
