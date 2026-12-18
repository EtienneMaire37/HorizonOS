#include <hal/generic_timer.h>
#include <time.h>
#include <util/vector.h>
#include <time/time.h>

struct timespec current_time;
bool time_initialized = false;

DEFINE_VECTOR(u64, uint64_t)

vector_u64_t sleep_queue = vector_u64_init;

bool tpause_supported = false;

#include <cpu/util.h>
#include <cpu/tsc.h>
#include <pic/timer.h>

void ksleep(generic_timestamp_t time)
{
    // * Should guarantee to wait AT LEAST time
    uint64_t deadline = hal_getmonotonic() + time;
    if (tpause_supported)
        tpause(1, deadline);
    else
    {
        disable_interrupts();
        hal_timer_add_new_deadline(deadline);
        // This shouldn't get used outside of early boot anyways
        while (last_timestamp < deadline)
        {
            enable_interrupts_and_hlt();
            disable_interrupts();
        }
        enable_interrupts();
    }
}
