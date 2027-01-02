#include <cpu/cpu_info.h>
#include <cpu/registers.h>
#include <multitasking/multitasking.h>
#include <cpu/util.h>
#include <util/assert.h>
#include <multitasking/preempt.h>

void disable_preemption(void)
{
    if (!multitasking) return;
    __atomic_add_fetch(&CPU_INFO.preempt_disable_depth, 1, __ATOMIC_ACQUIRE);
}
void enable_preemption(void)
{
    if (!multitasking) return;
    int ret = __atomic_sub_fetch(&CPU_INFO.preempt_disable_depth, 1, __ATOMIC_RELEASE);
    ASSUME(ret >= 0);
    if (ret == 0)
    {
        if (CPU_INFO.preempt_queued)
        {
            CPU_INFO.preempt_queued = false;
            switch_task();
        }
    }
}
