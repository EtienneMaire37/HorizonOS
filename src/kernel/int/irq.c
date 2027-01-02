#include <int/int.h>
#include <hal/generic_timer.h>
#include <multitasking/thread.h>
#include <multitasking/thread_map.h>
#include <multicore/spinlock.h>
#include <multitasking/poll.h>
#include <int/irq.h>
#include <ps2/ps2.h>
#include <pic/apic.h>
#include <terminal/textio.h>
#include <multitasking/multitasking.h>
#include <cpu/tsc.h>
#include <util/lambda.h>
#include <multitasking/queue.h>
#include <vfs/open_file_descriptor_vector.h>
#include <hal/generic_timer.h>

void handle_apic_irq(interrupt_registers_t* registers)
{
    bool sigint = false;
    bool do_task_switch = false;
    switch (registers->interrupt_number)
    {
    case GENERIC_TIMER_INT:
    {
        hal_timer_handle_irq();

        const generic_timestamp_t monotonic = hal_getmonotonic();

        uint32_t flags = acquire_spinlock_noint(&poll_queue.lock);
        // TODO: Sort the list for better performance
        poll_context_ll_item_t* it = poll_queue.first;
        poll_context_ll_item_t** last = &poll_queue.first;
        while (it)
        {
            poll_context_ll_item_t* cur = it;
            it = it->next;
            if (cur->data.deadline <= monotonic && cur->data.deadline != TIMESTAMP_INFINITE)
            {
                *last = cur->next;
                free(cur->data.fds);
                thread_ref_t thread = get_thread(cur->data.pid);
                free(cur);
                if (thread.ptr)
                {
                    // LOG(TRACE, "Moving thread \"%s\" back to the runnable queue", thread.ptr->name);
                    uint32_t flags = acquire_spinlock_noint(&thread.ptr->lock);
                    if (thread.ptr->state == TS_BLOCKED) thread.ptr->state = TS_RUNNABLE; // Do this so move_thread doesn't try to remove it from the polling queue a second time
                    bool ign = __move_thread(thread, &runnable_threads_queue, TS_RUNNABLE);
                    release_spinlock_noint(&thread.ptr->lock, flags);
                    thread_delete_ref(&thread);
                }
            }
            else
                last = &cur->next;
        }
        release_spinlock_noint(&poll_queue.lock, flags);

        if (current_thread.ptr)
        {
            if ((monotonic - current_thread.ptr->timeslice_start_time) >= MAX_TIMESLICE)
                do_task_switch = true;
        }
        break;
    }

    case APIC_PS2_1_INT:
    case APIC_PS2_2_INT:
        handle_ps2_irq(&sigint);
        break;

    case APIC_SPURIOUS_INT:
        LOG(TRACE, "APIC Spurious interrupt");
        return;

    default:
        break;
    }

    lapic_send_eoi();

    // if (sigint)
    //     task_send_signal_to_pgrp(SIGINT, tty_foreground_pgrp);
    if (do_task_switch)
        switch_task();
}
