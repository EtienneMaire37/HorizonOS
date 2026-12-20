#include <cpu/cpu_info.h>
#include <stdlib.h>
#include <cmos/cmos.h>
#include <pic/timer.h>
#include <cpu/tsc.h>
#include <multicore/spinlock.h>
#include <hal/generic_timer.h>
#include <string.h>
#include <util/vector.h>
#include <time/time.h>

DEFINE_VECTOR(u64, uint64_t)

generic_timestamp_t last_timestamp = 0, timestamp_remainder = 0;

static vector_u64_t timer_deadlines = vector_u64_init;
static generic_timestamp_t timer_deadline = 0;

generic_timestamp_t hal_getmonotonic(void)
{
    return rdtsc();
}
uint64_t hal_monotonic_getfrequency(void)
{
    return CPU_INFO.tsc_cycles_per_second;
}
bool hal_timers_initialized(void)
{
    return CPU_INFO.tsc_cycles_per_second != 0;
}

uint64_t __attribute__((const)) generic_timestamp_to_nanoseconds(generic_timestamp_t time)
{
    return 1000000000 * time / hal_monotonic_getfrequency();
}
generic_timestamp_t __attribute__((const)) nanoseconds_to_generic_timestamp(uint64_t nanos)
{
    return nanos * hal_monotonic_getfrequency() / 1000000000;
}
uint64_t __attribute__((const)) generic_timestamp_to_milliseconds(generic_timestamp_t time)
{
    return 1000 * time / hal_monotonic_getfrequency();
}
generic_timestamp_t __attribute__((const)) milliseconds_to_generic_timestamp(uint64_t millis)
{
    return millis * hal_monotonic_getfrequency() / 1000;
}

void hal_timer_init(void)
{
    {
        uint32_t eax, ebx, ecx = 0, edx;
        cpuid(1, eax, ebx, ecx, edx);
        lapic_timer_tsc_deadline_mode_support = !!(ecx & (1 << 24));
    }
    
    // For now, but really shouldn't assert this
    // TODO: Add support to lapic timer in one shot mode
    ASSERT(lapic_timer_tsc_deadline_mode_support);
    
    try_calibrate_tsc_with_cpuid();

    rtc_wait_while_updating();

    uint64_t start_tsc = rdtsc();

    if (lapic)
    {
        lapic->divide_configuration_register = LAPIC_TIMER_DIVIDE_BY_16;
        lapic->initial_count_register = 0xffffffff;
    }
    else
    {
        wrmsr(IA32_X2APIC_DIV_CONF_MSR, LAPIC_TIMER_DIVIDE_BY_16);
        wrmsr(IA32_X2APIC_INIT_COUNT_MSR, 0xffffffff);
    }

    rtc_wait_while_updating();

    uint64_t tsc_per_second = rdtsc() - start_tsc;

    if (!CPU_INFO.tsc_cycles_per_second)
        CPU_INFO.tsc_cycles_per_second = tsc_per_second;

    if (lapic)
        lapic->lvt_timer_register = APIC_TIMER_INT | LAPIC_TIMER_TSC_DEADLINE;
    else
        wrmsr(IA32_X2APIC_LVT_TIMER_MSR, APIC_TIMER_INT | LAPIC_TIMER_TSC_DEADLINE);

    last_timestamp = hal_getmonotonic();
}

void hal_timer_add_new_deadline(generic_timestamp_t absolute_timestamp)
{
    if (absolute_timestamp == 0) return;
    uint32_t flags = acquire_spinlock_noint(&timer_deadlines.lock);
    size_t len = timer_deadlines.size;
    if (len == 0 || absolute_timestamp < timer_deadline)
        __vector_u64_push_back(&timer_deadlines, absolute_timestamp);
    else
    {
        if (absolute_timestamp > *__vector_u64_at(&timer_deadlines, 0))
        {
            __vector_u64_push_back(&timer_deadlines, 0);
            memmove((uint8_t*)timer_deadlines.data + sizeof(uint64_t), timer_deadlines.data, len * sizeof(uint64_t));
            *__vector_u64_at(&timer_deadlines, 0) = absolute_timestamp;
        }
        else
        {
            for (ssize_t i = len - 1; i >= 0; i--)
            {
                uint64_t cur = *__vector_u64_at(&timer_deadlines, i);
                if (absolute_timestamp <= cur)
                {
                    if (cur == absolute_timestamp)
                    {
                        release_spinlock_noint(&timer_deadlines.lock, flags);
                        return;
                    }
                    __vector_u64_push_back(&timer_deadlines, 0);
                    memmove((uint8_t*)timer_deadlines.data + sizeof(uint64_t) * (i + 2), timer_deadlines.data + (i + 1), (len - i - 1) * sizeof(uint64_t));
                    *__vector_u64_at(&timer_deadlines, i + 1) = absolute_timestamp;
                    break;
                }
            }
        }
    }
    uint64_t closest_deadline = *__vector_u64_at(&timer_deadlines, len);
    if (len == 0 || timer_deadline > closest_deadline)
    {
        timer_deadline = closest_deadline;
        apic_timer_set_next_deadline(closest_deadline);
    }
    release_spinlock_noint(&timer_deadlines.lock, flags);
}
void hal_timer_handle_irq(void)
{
    uint32_t flags = acquire_spinlock_noint(&timer_deadlines.lock);
    const uint64_t tsc = hal_getmonotonic();
    size_t len;
    while (true)
    {
        len = timer_deadlines.size;
        if (len == 0)
            break;
        uint64_t new_deadline = *__vector_u64_at(&timer_deadlines, len - 1);
        __vector_u64_pop_back(&timer_deadlines);
        if (new_deadline > tsc)
        {
            timer_deadline = new_deadline;
            apic_timer_set_next_deadline(new_deadline);
            break;
        }
    }
    release_spinlock_noint(&timer_deadlines.lock, flags);
    resolve_time();
}

