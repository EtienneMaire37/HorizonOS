#include <hal/generic_timer.h>
#include <cpu/cpu_info.h>
#include <cpu/util.h>
#include <vfs/open_file_descriptor_vector_def.h>
#include <multitasking/virtual_address_space.h>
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
#include <multitasking/addresses.h>

bool multitasking = false;

thread_ref_t current_thread = { NULL };

// queues
thread_queue_t runnable_threads_queue = { 0, 0, NULL },
               stopped_threads_queue  = { 0, 0, NULL },
               waiting_threads_queue  = { 0, 0, NULL },
               dead_threads_queue     = { 0, 0, NULL };
poll_context_ll_t poll_queue = poll_context_ll_init;

void context_switch(thread_t* old_tcb, thread_t* next_tcb)
{
    ASSUME(next_tcb);

    next_tcb->cpu_struct = get_cpu_struct();
    next_tcb->timeslice_start_time = hal_getmonotonic();
    hal_timer_add_new_deadline(next_tcb->timeslice_start_time + MAX_TIMESLICE);
    
    swapgs();
    if (old_tcb)
    {
        old_tcb->fs_base = rdfsbase(next_tcb->cpu_struct->cpu_info.fsgsbase);
        old_tcb->gs_base = rdgsbase(next_tcb->cpu_struct->cpu_info.fsgsbase);
        fpu_save_state_explicit(old_tcb->fpu_state, next_tcb->cpu_struct->cpu_info.xsave_instruction, next_tcb->cpu_struct->cpu_info.fpu_state_component_bitmap );
    }

    ___context_switch_registers_and_vas(old_tcb, next_tcb);
}

void context_switch_end(thread_t* next)
{
    ASSUME(next);

    fpu_restore_state_explicit(next->fpu_state, next->cpu_struct->cpu_info.xsave_instruction, next->cpu_struct->cpu_info.fpu_state_component_bitmap );
    wrfsbase(next->fs_base, next->cpu_struct->cpu_info.fsgsbase);
    wrgsbase(next->gs_base, next->cpu_struct->cpu_info.fsgsbase);
    swapgs();

    wrgsbase((uint64_t)next->cpu_struct, next->cpu_struct->cpu_info.fsgsbase);
}
void switch_task_end(thread_t* next)
{
    ASSUME(next);

    if (current_thread.ptr)
    {
        uint32_t flags = acquire_spinlock_noint(&current_thread.ptr->lock);
        if (next != current_thread.ptr)
            current_thread.ptr->running = false;
        release_spinlock_noint(&current_thread.ptr->lock, flags);
    }
    thread_delete_ref(&current_thread);
    current_thread.ptr = next;
    // LOG(TRACE, "Switched to thread \"%s\"", next->name);
    
    CPU_INFO.preempt_queued = false;
    enable_preemption();
}

void context_switch_and_switch_task_end(thread_t* prev, thread_t* next)
{
    (void)prev;
    context_switch_end(next);
    switch_task_end(next);
}

void switch_task(void)
{
    if (CPU_INFO.preempt_disable_depth)
    {
        CPU_INFO.preempt_queued = true;
        return;
    }
    // Interrupts NEED to be enabled for idle time to work properly
    ASSUME(get_rflags() & (1 << 9));
    disable_preemption();

    if (current_thread.ptr)
    {
        uint32_t flags = acquire_spinlock_noint(&current_thread.ptr->lock);
        if (current_thread.ptr->state == TS_RUNNABLE)
        {
            bool ignore = __move_thread(current_thread, &runnable_threads_queue, TS_RUNNABLE);
        }
        release_spinlock_noint(&current_thread.ptr->lock, flags);
    }

    thread_t* cur = current_thread.ptr;

    disable_interrupts();
    thread_ref_t next = schedule();
    while (!next.ptr)
    {
        // LOG(TRACE, "Scheduler picked idle time");
        
        enable_interrupts_and_hlt();
        // TODO: MONITOR/MWAIT
        disable_interrupts();
        next = schedule();
    }
    enable_interrupts();
    // LOG(TRACE, "Scheduler picked process \"%s\"", next.ptr->name);
    if (next.ptr != cur)
    {
        context_switch(cur, next.ptr);
        context_switch_end(cur);
    }
    switch_task_end(cur);
}

void multitasking_init(void)
{
    utf32_buffer_init(&keyboard_input_buffer);
    utf32_buffer_init(&keyboard_buffered_input_buffer);
    init_process_map();
}
void multitasking_start(void)
{
    __atomic_store_n(&multitasking, true, __ATOMIC_SEQ_CST);
    switch_task();
    __builtin_unreachable();
}

pid_t generate_pid(void)
{
    static _Atomic pid_t pid = 1;
    return pid++;
}

thread_ref_t run_kernel_thread(const char* name, void (*func)(void))
{
    LOG(DEBUG, "Creating kernel task \"%s\" from function", name);

    thread_t* thread = calloc(1, sizeof(*thread));
    thread_ref_t ref = { thread };
    if (!thread) return ref;
    thread->state = TS_RUNNABLE;
    thread->ring = RING_0;
    thread->fpu_state = fpu_state_create();
    thread->lock = SPINLOCK_NOINT_INIT;
    thread->open_file_table = OPEN_FILE_DESCRIPTOR_ENTRIES_VECTOR_INIT;
    thread->pid = generate_pid();
    thread->pgid = thread->pid;
    thread->ppid = 0;
    thread->refcount = 1;
    thread->running = false;
    thread_set_name(ref, name);
    thread->cr3 = create_empty_vas(PG_SUPERVISOR);
    // No sigaction initialization needed as we already calloc and the default values are all 0

    thread->rsp = TASK_STACK_TOP_ADDRESS - 8;
    thread_setup_stack(thread, (uint64_t)func);
    bool could_start = move_thread(ref, &runnable_threads_queue, TS_RUNNABLE);
    ASSUME(could_start);
    add_thread(ref);

    LOG(DEBUG, "Done");

    return ref;
}
