#include <cpu/registers.h>
#include <multitasking/multitasking.h>
#include <cpu/util.h>
#include <util/assert.h>
#include <multitasking/preempt.h>

bool preemt_queued = false;
int preemt_disable_depth = 0;

uint32_t disable_preemption()
{
    uint32_t ret = get_rflags();
    disable_interrupts();
    preemt_disable_depth++;
    return ret;
}
void enable_preemption(uint32_t flags)
{
    int ret = --preemt_disable_depth;
    ASSUME(ret >= 0);
    if (ret == 0)
    {
        set_rflags_if(flags);
        if (preemt_queued)
        {
            preemt_queued = false;
            switch_task();
        }
    }
}
