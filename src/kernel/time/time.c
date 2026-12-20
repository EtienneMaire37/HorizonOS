#include <cpu/registers.h>
#include <hal/generic_timer.h>
#include <time.h>
#include <time/time.h>
#include <util/vector.h>
#include <time/time.h>
#include <cpu/util.h>
#include <cpu/tsc.h>
#include <pic/timer.h>

struct timespec current_time;
bool time_initialized = false;

DEFINE_VECTOR(u64, uint64_t)

bool tpause_supported = false;

spinlock_noint_t time_lock = SPINLOCK_NOINT_INIT;

void resolve_time(void)
{
    uint32_t flags = acquire_spinlock_noint(&time_lock);
    if (hal_timers_initialized())
    {
        uint64_t new_tsc = hal_getmonotonic();
        uint64_t tsc_diff = new_tsc - last_timestamp;
        last_timestamp = new_tsc;
        timestamp_remainder += tsc_diff;

        uint64_t seconds_inc = timestamp_remainder / hal_monotonic_getfrequency();
        uint64_t cycles_left = timestamp_remainder % hal_monotonic_getfrequency();

        uint64_t fractional_nsec = (cycles_left * 1000000000ULL) / hal_monotonic_getfrequency();

        current_time.tv_sec += seconds_inc;
        current_time.tv_nsec += fractional_nsec;

        timestamp_remainder = cycles_left - ((fractional_nsec * hal_monotonic_getfrequency()) / 1000000000ULL);

        if (current_time.tv_nsec >= 1000000000)
        {
            current_time.tv_sec += current_time.tv_nsec / 1000000000;
            current_time.tv_nsec %= 1000000000;
        }
    }
    release_spinlock_noint(&time_lock, flags);
}

void ksleep(generic_timestamp_t time)
{
    // * Should guarantee to wait AT LEAST time
    uint64_t deadline = hal_getmonotonic() + time;
    if (tpause_supported)
        tpause(1, deadline);
    else
    {
        ASSUME(get_rflags() & (1 << 9));
        disable_interrupts();
        hal_timer_add_new_deadline(deadline);
        while (last_timestamp < deadline)
        {
            enable_interrupts_and_hlt();
            disable_interrupts();
        }
        enable_interrupts();
    }
}
