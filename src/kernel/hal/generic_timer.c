#include <int/int.h>
#include <pit/pit.h>
#include <debug/out.h>
#include <pic/apic.h>
#include <cpu/cpu_info.h>
#include <stdlib.h>
#include <cmos/cmos.h>
#include <cpu/tsc.h>
#include <multicore/spinlock.h>
#include <hal/generic_timer.h>
#include <string.h>
#include <util/vector.h>
#include <time/time.h>

DEFINE_VECTOR(u64, uint64_t)

volatile generic_timestamp_t last_timestamp = 0, timestamp_remainder = 0;

static vector_u64_t timer_deadlines = vector_u64_init;
static generic_timestamp_t timer_deadline = 0;

generic_timer_deadline_method_t hal_deadline_method = DM_NONE;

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
    return CPU_INFO.hal_timers_initialized;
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
    if (CPU_INFO.cpuid_highest_function_parameter >= 1)
    {
        uint32_t eax, ebx, ecx = 0, edx;
        cpuid(1, eax, ebx, ecx, edx);
        CPU_INFO.lapic_timer_tsc_deadline_mode_support = !!(ecx & (1 << 24));
    }
    
    if (CPU_INFO.lapic_timer_tsc_deadline_mode_support)
    {
        hal_deadline_method = DM_LAPIC_TSC_DEADLINE;
        printf("HAL using the LAPIC timer in TSC-deadline mode\n");
        LOG(DEBUG, "HAL using the LAPIC timer in TSC-deadline mode");
    }
    else
    {
        hal_deadline_method = DM_LAPIC_ONE_SHOT;
        printf("HAL using the LAPIC timer in one-shot mode\n");
        LOG(DEBUG, "HAL using the LAPIC timer in one-shot mode");
    }
    // TODO: Other fallbacks
    
    if (CPU_INFO.cpuid_highest_extended_function_parameter >= 0x80000007)
    {
        uint32_t eax, ebx, ecx, edx = 0;
        cpuid(0x80000007, eax, ebx, ecx, edx);
        CPU_INFO.tsc_is_invariant = !!(edx & (1 << 8));
    }

    // // TODO: Use HPET as a fallback and/or recompute tsc frequency on smi
    // ASSERT(CPU_INFO.tsc_is_invariant);
    
    if (CPU_INFO.cpuid_highest_function_parameter >= 0x15)
    {
        uint32_t eax = 0, ebx = 0, ecx = 0, edx;
        cpuid(0x15, eax, ebx, ecx, edx);
        if (eax != 0 && ebx != 0 && ecx != 0)
            CPU_INFO.tsc_cycles_per_second = (uint64_t)ecx * ebx / eax;
    }

    // Map PIT IRQ
    apic_map_irq_from_source(0, APIC_PIT_INT);
    
    {
        // Measure lapic and tsc frequencies
        const uint32_t lapic_divide_factor = 16;
        const uint32_t lapic_divide_conf = LAPIC_TIMER_DIVIDE_BY_16;
    
        lapic_write_divide_configuration(lapic_divide_conf);
        lapic_write_initial_count(0xffffffff);

        lfence();
        uint64_t start_tsc = rdtsc();

        // The lowest this value can be is 19 theoratically but i would never make it less than 25 honestly
        const int frac = 25;

        // TODO: Use other timers to calibrate and use pit as a fallback since there
        // is no guarantee it is present (and it is not really precise)
        pit_channel0_write_reload_count(0xffff);
        while (pit_channel0_read_count() >= 0xffff - PIT_FREQUECY_NUM / PIT_FREQUECY_DENOM / frac)
            __builtin_ia32_pause();
        apic_mask_irq_from_source(0);

        // * "The RDTSCP instruction is not a serializing instruction, but it does
        // * wait until all previous instructions have executed and all previous
        // * loads are globally visible." -> Intel Manual Vol. 2B 4-561
        
        // read tsc before local apic because rdtsc is really fast
        uint64_t end_tsc = rdtscp(NULL);
        lfence();

        uint64_t tsc_per_second = (end_tsc - start_tsc) * frac;
        CPU_INFO.lapic_timer_one_shot_frequency = (uint64_t)(0xffffffff - lapic_read_current_count()) * frac; // don't need * lapic_divide_factor; as it would get cancelled out later anyways
        LOG(TRACE, "LAPIC Timer Frequency: %" PRIu64, CPU_INFO.lapic_timer_one_shot_frequency);
        if (!CPU_INFO.tsc_cycles_per_second)
            CPU_INFO.tsc_cycles_per_second = tsc_per_second;
    }

    if (hal_deadline_method == DM_LAPIC_TSC_DEADLINE)
        lapic_write_timer_lvt(APIC_TIMER_INT | LAPIC_TIMER_TSC_DEADLINE);
    else if (hal_deadline_method == DM_LAPIC_ONE_SHOT)
        lapic_write_timer_lvt(APIC_TIMER_INT | LAPIC_TIMER_ONE_SHOT);
    else
        abort();

    CPU_INFO.hal_timers_initialized = true;

    last_timestamp = hal_getmonotonic();
}

void hal_timer_add_new_deadline(generic_timestamp_t absolute_timestamp)
{
    ASSUME(hal_timers_initialized());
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
        ___hal_timer_set_next_deadline(closest_deadline);
    release_spinlock_noint(&timer_deadlines.lock, flags);
}
void hal_timer_handle_irq(void)
{
    // printf("hal, handling irq\n");
    uint32_t flags = acquire_spinlock_noint(&timer_deadlines.lock);
    const uint64_t tsc = hal_getmonotonic();
    size_t len;
    while (true)
    {
        len = timer_deadlines.size;
        if (len == 0)
            break;
        uint64_t new_deadline = *__vector_u64_at(&timer_deadlines, len - 1);
        if (new_deadline > tsc)
        {
            ___hal_timer_set_next_deadline(new_deadline);
            break;
        }
        // printf("hal, removing deadline %" PRIu64 "\n", (uint64_t)new_deadline);
        __vector_u64_pop_back(&timer_deadlines);
    }
    release_spinlock_noint(&timer_deadlines.lock, flags);
    resolve_time();
}

void ___hal_timer_set_next_deadline(generic_timestamp_t deadline)
{
    ASSUME(!(deadline >> 64));
    // printf("hal, setting next deadline to %" PRIu64 "\n", (uint64_t)deadline);
    timer_deadline = deadline;
    if (hal_deadline_method == DM_LAPIC_TSC_DEADLINE)
        wrmsr(IA32_TSC_DEADLINE_MSR, deadline);
    else if (hal_deadline_method == DM_LAPIC_ONE_SHOT)
    {
        if (deadline == 0)
            lapic_write_initial_count(0);
        else
        {
            generic_timestamp_t monotonic = hal_getmonotonic();
            // Use a 128 bit type to fix overflow bugs
            generic_timestamp_t offset = deadline - monotonic;
            uint64_t count = monotonic >= deadline ? 1 : CPU_INFO.lapic_timer_one_shot_frequency * offset / hal_monotonic_getfrequency();
            if (count == 0) count = 1;
            // if (count == 1)
            //     printf("hal, sending interrupt immediately\n");
            lapic_write_initial_count(count);
        }
    }
    else
        abort();
}
