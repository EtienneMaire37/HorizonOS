#include <multitasking/thread_map.h>
#include <multitasking/preempt.h>
#include <multitasking/thread.h>
#include <multicore/spinlock.h>
#include <io/keyboard.h>
#include <terminal/textio.h>
#include <cpu/registers.h>
#include <cpu/segbase.h>
#include <fpu/fpu.h>
#include <multitasking/queue.h>
#include <multitasking/multitasking.h>
#include <multitasking/scheduler.h>

thread_ref_t current_thread = { NULL };

// queues
thread_queue_t runnable_threads_queue = { 0, 0, NULL };

void context_switch(thread_t* old_tcb, thread_t* next_tcb)
{
    ASSERT(next_tcb);
    
    swapgs();
    if (old_tcb)
    {
        old_tcb->fs_base = rdfsbase();
        old_tcb->gs_base = rdgsbase();
        fpu_save_state(old_tcb->fpu_state);
    }

    ___context_switch_registers_and_vas(old_tcb, next_tcb);

    fpu_restore_state(next_tcb->fpu_state);
    wrfsbase(next_tcb->fs_base);
    wrgsbase(next_tcb->gs_base);
    swapgs();
}

void switch_task_end(thread_t* next)
{
    ASSERT(current_thread.ptr);
    uint32_t flags = acquire_spinlock_noint(&current_thread.ptr->lock);
    if (!current_thread.ptr->queue)
    {
        bool ignore = __move_thread(current_thread, &runnable_threads_queue, TS_RUNNABLE);
        current_thread.ptr->running = false;
    }
    thread_delete_ref(&current_thread);
    current_thread.ptr = next;
}

void switch_task(void)
{
    if (preemt_disable_depth)
    {
        preemt_queued = true;
        return;
    }
    // Interrupts NEED to be enabled for idle time to work properly
    ASSERT(get_rflags() & (1 << 9));
    thread_ref_t next = schedule();
    while (!next.ptr)
    {
        hlt();
        next = schedule();
    }
    if (next.ptr != current_thread.ptr)
        context_switch(current_thread.ptr, next.ptr);
    switch_task_end(next.ptr);
}

void multitasking_init(void)
{
    utf32_buffer_init(&keyboard_input_buffer);
    utf32_buffer_init(&keyboard_buffered_input_buffer);
    init_process_map();
}
void multitasking_start(void)
{
    switch_task();
}

thread_ref_t run_kernel_thread(const char* name, void (*func)(void))
{
    (void)name;
    (void)func;
    return (thread_ref_t){ NULL };
}
