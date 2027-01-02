#include <abi-bits/errno.h>
#include <abi-bits/wait.h>
#include <util/hash.h>
#include <cpu/cpu_info.h>
#include <hal/generic_timer.h>
#include <time/time.h>
#include <cpu/tsc.h>
#include <multitasking/multitasking.h>
#include <multitasking/virtual_address_space.h>
#include <multitasking/queue.h>
#include <vfs/open_file_descriptor_vector.h>
#include <gdt/gdt.h>
#include <multicore/spinlock.h>
#include <multitasking/thread.h>
#include <multitasking/poll.h>
#include <multitasking/thread_map.h>
#include <fpu/fpu.h>
#include <string.h>
#include <stdlib.h>

const uint64_t task_rsp_offset = offsetof(thread_t, rsp);
const uint64_t task_cr3_offset = offsetof(thread_t, cr3);

void ___thread_free(thread_ref_t ref)
{
    thread_t* ptr = ref.ptr;
    ASSUME(ptr);
    free_vas(ptr->cr3);
    fpu_state_destroy(&ptr->fpu_state);
    ofdv_closeall(&ptr->open_file_table);
    free(ptr);
}

void thread_delete_ref(thread_ref_t* ref)
{
    if (!ref) return;
    if (!ref->ptr) return;
    if (__atomic_sub_fetch(&ref->ptr->refcount, 1, __ATOMIC_RELEASE) <= 0)
    {
        // Same as with the other refcounting implementation
        // ___thread_free(*ref);
    }
    ref->ptr = NULL;
}
thread_ref_t thread_copy_ref(thread_ref_t ref)
{
    if (!ref.ptr) return (thread_ref_t){ NULL };
    __atomic_fetch_add(&ref.ptr->refcount, 1, __ATOMIC_ACQUIRE);
    return ref;
}

bool is_thread_state_transition_allowed(thread_state_t from, thread_state_t to)
{
    (void)to;
    if (from == TS_DEAD) return false;
    return true;
}

bool __move_thread(thread_ref_t ref, thread_queue_t* tq, thread_state_t state)
{
    thread_t* thread = ref.ptr;
    ASSUME(thread);
    if (!is_thread_state_transition_allowed(thread->state, state))
        return false;
    thread_state_t old_state = thread->state;
    if (thread->state == TS_BLOCKED)
        poll_queue_remove_by_pid(thread->pid);
    thread->state = state;
    if (thread->queue)
        thread_queue_remove_pid(thread->queue, thread->pid);
    thread->queue = tq;
    if (tq)
        thread_queue_add_pid(tq, thread->pid);
    return true;
}
bool move_thread(thread_ref_t ref, thread_queue_t* tq, thread_state_t state)
{
    thread_t* thread = ref.ptr;
    ASSUME(thread);
    uint32_t flags = acquire_spinlock_noint(&thread->lock);
    bool ret = __move_thread(ref, tq, state);
    release_spinlock_noint(&thread->lock, flags);
    return ret;
}

void thread_set_name(thread_ref_t ref, const char* name)
{
    ASSUME(ref.ptr);
    ASSUME(name);
    const size_t len = sizeof(ref.ptr->name);
    snprintf(ref.ptr->name, len, "%s", name);
    ref.ptr->name[len - 1] = 0;
}

void thread_setup_stack_ex(thread_t* thread,
    uint64_t entry_point, uint64_t ret_rsp, uint64_t rflags,
    uint64_t rbx, uint64_t r12, uint64_t r13, uint64_t r14, uint64_t r15, uint64_t rbp)
{
    // For alignment
    thread_stack_push(thread, 0);

    thread_stack_push(thread, (thread->ring == RING_0) ? KERNEL_DATA_SEGMENT : USER_DATA_SEGMENT);
    thread_stack_push(thread, ret_rsp);
    thread_stack_push(thread, rflags);
    thread_stack_push(thread, (thread->ring == RING_0) ? KERNEL_CODE_SEGMENT : USER_CODE_SEGMENT);
    thread_stack_push(thread, entry_point);

    thread_stack_push(thread, (uint64_t)iretq_instruction);
    thread_stack_push(thread, (uint64_t)context_switch_and_switch_task_end);

    thread_stack_push(thread, rbx);             // rbx
    thread_stack_push(thread, r12);             // r12
    thread_stack_push(thread, r13);             // r13
    thread_stack_push(thread, r14);             // r14
    thread_stack_push(thread, r15);             // r15
    thread_stack_push(thread, rbp);             // rbp

    thread_stack_push(thread, 0);               // rflags
}

void thread_setup_stack(thread_t* thread, uint64_t entry_point)
{
    thread_setup_stack_ex(thread, entry_point, thread->rsp, 0x202, 0, 0, 0, 0, 0, 0);
}

void thread_stack_push(thread_t* thread, uint64_t value)
{
    thread->rsp -= 8;

    thread_write_at_address_8b(thread, (physical_address_t)thread->rsp, value);
}

void thread_stack_push_auxv(thread_t* thread, Elf64_auxv_t val)
{
    thread_stack_push(thread, val.a_un.a_val);
    thread_stack_push(thread, val.a_type);
}

void thread_write_at_address_1b(thread_t* thread, uint64_t address, uint8_t value)
{
    if (thread->cr3 == physical_null)
    {
        LOG(WARNING, "Kernel tried to write into a null vas");
        return;
    }

    uint8_t* ptr = (uint8_t*)virtual_to_physical((uint64_t*)(thread->cr3 + PHYS_MAP_BASE), address);

    *ptr = value;
}

void thread_write_at_aligned_address_8b(thread_t* thread, uint64_t address, uint64_t value)
{
    if (thread->cr3 == physical_null)
    {
        LOG(WARNING, "thread_write_at_aligned_address_8b: Kernel tried to write into a null vas");
        return;
    }
    ASSUME(!(address & 7));

    uint64_t* ptr = (uint64_t*)virtual_to_physical((uint64_t*)(thread->cr3 + PHYS_MAP_BASE), address);

    *ptr = value;
}

void thread_write_at_address_8b(thread_t* thread, uint64_t address, uint64_t value)
{
    if (thread->cr3 == physical_null)
    {
        LOG(WARNING, "Kernel tried to write into a null vas");
        return;
    }

    thread_write_at_address_1b(thread, address + 0, (value >> 0)  & 0xff);
    thread_write_at_address_1b(thread, address + 1, (value >> 8)  & 0xff);
    thread_write_at_address_1b(thread, address + 2, (value >> 16) & 0xff);
    thread_write_at_address_1b(thread, address + 3, (value >> 24) & 0xff);

    thread_write_at_address_1b(thread, address + 4, (value >> 32) & 0xff);
    thread_write_at_address_1b(thread, address + 5, (value >> 40) & 0xff);
    thread_write_at_address_1b(thread, address + 6, (value >> 48) & 0xff);
    thread_write_at_address_1b(thread, address + 7, (value >> 56) & 0xff);
}

uint8_t thread_read_at_address_1b(thread_t* thread, uint64_t address)
{
    if (thread->cr3 == physical_null)
    {
        LOG(WARNING, "Kernel tried to write into a null vas");
        return 0;
    }

    uint8_t* ptr = (uint8_t*)virtual_to_physical((uint64_t*)(thread->cr3 + PHYS_MAP_BASE), address);

    return *ptr;
}

uint64_t thread_read_at_aligned_address_8b(thread_t* thread, uint64_t address)
{
    if (thread->cr3 == physical_null)
    {
        LOG(WARNING, "thread_write_at_aligned_address_8b: Kernel tried to write into a null vas");
        return 0;
    }
    ASSUME(!(address & 7));

    uint64_t* ptr = (uint64_t*)virtual_to_physical((uint64_t*)(thread->cr3 + PHYS_MAP_BASE), address);

    return *ptr;
}

uint64_t thread_read_at_address_8b(thread_t* thread, uint64_t address)
{
    if (thread->cr3 == physical_null)
    {
        LOG(WARNING, "Kernel tried to write into a null vas");
        return 0;
    }

    return (((uint64_t)thread_read_at_address_1b(thread, address + 0) <<  0) |
            ((uint64_t)thread_read_at_address_1b(thread, address + 1) <<  8) |
            ((uint64_t)thread_read_at_address_1b(thread, address + 2) << 16) |
            ((uint64_t)thread_read_at_address_1b(thread, address + 3) << 24) |
            ((uint64_t)thread_read_at_address_1b(thread, address + 4) << 32) |
            ((uint64_t)thread_read_at_address_1b(thread, address + 5) << 40) |
            ((uint64_t)thread_read_at_address_1b(thread, address + 6) << 48) |
            ((uint64_t)thread_read_at_address_1b(thread, address + 7) << 56));
}

void thread_sleep_until(generic_timestamp_t deadline)
{
    ASSUME(deadline != TIMESTAMP_INFINITE);
    while (deadline > hal_getmonotonic())
        thread_ppoll_until(NULL, 0, deadline, NULL);
}

int thread_ppoll_until(struct pollfd* fds, nfds_t nfds,
                       generic_timestamp_t deadline,
                       const sigset_t* sigmask)
{
    // IMPORTANT:
    // TODO: Make sigmask atomic with respect to signals
    (void)sigmask;
    
    uint32_t flags = acquire_spinlock_noint(&poll_queue.lock);

        // I don't think we need to lock the current_thread structure
        // since we only ever change this value from a single context anyways
        current_thread.ptr->poll_ret = 0;
        // LOG(TRACE, "Blocking thread \"%s\"", current_thread.ptr->name);
        bool blocked = move_thread(current_thread, NULL, TS_BLOCKED);
        if (blocked)
        {
            // LOG(TRACE, "Moving thread \"%s\" to poll queue", current_thread.ptr->name);
            hal_timer_add_new_deadline(deadline);
            __poll_context_ll_push_front(&poll_queue, (poll_context){ .pid = current_thread.ptr->pid, .fds = fds, .nfds = nfds, .deadline = deadline });
        }

    release_spinlock_noint(&poll_queue.lock, flags);

    ASSUME(CPU_INFO.preempt_disable_depth == 0);
    switch_task();

    return current_thread.ptr->poll_ret;
}

void __thread_kill(thread_ref_t thread, int code)
{
    ASSUME(thread.ptr);
    uint32_t flags = acquire_spinlock_noint(&thread.ptr->lock);
    thread.ptr->return_code = code;
    bool ign = __move_thread(thread, &dead_threads_queue, TS_DEAD);
    release_spinlock_noint(&thread.ptr->lock, flags);
    // TODO: Reparent all children to init process
    // TODO: Remove all this duplicate code
    thread_ref_t parent = get_thread(thread.ptr->ppid);
    if (parent.ptr)
    {
        uint32_t flags = acquire_spinlock_noint(&parent.ptr->lock);
        if ((parent.ptr->wait_pid <  -1 && thread.ptr->pgid == -parent.ptr->wait_pid)
         || (parent.ptr->wait_pid == -1)
         || (parent.ptr->wait_pid ==  0 && thread.ptr->pgid ==  parent.ptr->wait_pgid)
         || (parent.ptr->wait_pid >   0 && thread.ptr->pid  ==  parent.ptr->wait_pid))
        {
            parent.ptr->wait_ret_status = code; // mlibc specific
            bool ign = __move_thread(parent, &runnable_threads_queue, TS_RUNNABLE);
            parent.ptr->wait_ret_pid = thread.ptr->pid;

            // If the thread was killed and waited on, reap it
            thread_queue_remove_pid(&dead_threads_queue, thread.ptr->pid);
            remove_thread(thread.ptr->pid);
        }
        release_spinlock_noint(&parent.ptr->lock, flags);
    }
    thread_delete_ref(&parent);
    if (current_thread.ptr == thread.ptr) switch_task();
}

void thread_send_signal(thread_ref_t thread, int sig)
{
    ASSUME(thread.ptr);
    if (sig >= NUM_SIGNALS || sig < 0) return;
    if (sig >= SIGRTMIN && sig < SIGRTMAX) FATAL("Real time signals are not implemented");
    // TODO: Add a flag if thread is being waited on
    uint32_t flags = acquire_spinlock_noint(&thread.ptr->lock);
    switch ((uintptr_t)thread.ptr->signal_actions[sig].sa_handler)
    {
    case (uintptr_t)SIG_DFL:
    {
        enum { Term, Ign, Core, Stop, Cont } default_action;
        switch (sig)
        {
        // From the linux manpages (in order)
        case SIGALRM:
        // case SIGEMT:
        case SIGHUP:
        case SIGINT:
        case SIGIO:
        case SIGKILL:
        // case SIGLOST:
        case SIGPIPE:
        // case SIGPOLL:
        case SIGPROF:
        case SIGPWR:
        case SIGSTKFLT:
        case SIGTERM:
        case SIGUSR1:
        case SIGUSR2:
        case SIGVTALRM:
            default_action = Term;
            break;
        default:
            default_action = Ign;
            break;
        case SIGABRT:
        case SIGBUS:
        case SIGFPE:
        case SIGILL:
        // case SIGIOT:
        case SIGQUIT:
        case SIGSEGV:
        case SIGSYS:
        case SIGTRAP:
        // case SIGUNUSED:
        case SIGXCPU:
        case SIGXFSZ:
            default_action = Core;
            break;
        case SIGSTOP:
        case SIGTSTP:
        case SIGTTIN:
        case SIGTTOU:
            default_action = Stop;
            break;
        case SIGCONT:
            default_action = Cont;
            break;
        }
        switch (default_action)
        {
        case Term:
            __thread_kill(thread, sig & 0x7f);
            break;
        case Ign:
            break;
        case Core:
            // TODO: Actual core dump
            __thread_kill(thread, sig & 0x7f);
            break;
        case Stop:
            ;
            bool ignore_stop = __move_thread(thread, &stopped_threads_queue, TS_STOPPED);
            thread.ptr->stopped_since_wait = true;
            goto notify_parent;
        case Cont:
            ;
            bool ignore_cont = __move_thread(thread, &stopped_threads_queue, TS_RUNNABLE);
            thread.ptr->continued_since_wait = true;
            goto notify_parent;
        }
        break;
    notify_parent:
        ;
        thread_ref_t parent = get_thread(thread.ptr->ppid);
        if (parent.ptr)
        {
            uint32_t flags = acquire_spinlock_noint(&parent.ptr->lock);
            if ((parent.ptr->wait_pid <  -1 && thread.ptr->pgid == -parent.ptr->wait_pid)
             || (parent.ptr->wait_pid == -1)
             || (parent.ptr->wait_pid ==  0 && thread.ptr->pgid ==  parent.ptr->wait_pgid)
             || (parent.ptr->wait_pid >   0 && thread.ptr->pid  ==  parent.ptr->wait_pid))
            {
                if ((parent.ptr->wait_options & WUNTRACED) && default_action == Stop)
                {
                    parent.ptr->wait_ret_status = 0x7f; // mlibc specific
                    bool ign = __move_thread(parent, &runnable_threads_queue, TS_RUNNABLE);
                    thread.ptr->stopped_since_wait = false;
                }
                else if ((parent.ptr->wait_options & WCONTINUED) && default_action == Cont)
                {
                    parent.ptr->wait_ret_status = 0xffff; // mlibc specific
                    bool ign = __move_thread(parent, &runnable_threads_queue, TS_RUNNABLE);
                    thread.ptr->continued_since_wait = false;
                }
                parent.ptr->wait_ret_pid = thread.ptr->pid;
            }
            release_spinlock_noint(&parent.ptr->lock, flags);
        }
        thread_delete_ref(&parent);
        break;
    }
    case (uintptr_t)SIG_IGN:
        break;
    default:
        FATAL("Signal handling not implemented");
    }
    release_spinlock_noint(&thread.ptr->lock, flags);
}

void thread_exit(int ret)
{
    __thread_kill(current_thread, (ret & 0xff) << 8);
}

int thread_wait4(thread_ref_t thread, pid_t pid, int* wstatus, int options, struct rusage* rusage, pid_t* ret_pid)
{
    ASSUME(thread.ptr);
    (void)rusage;
    if (options & ~(WNOHANG | WUNTRACED | WCONTINUED)) return EINVAL;
    if (ret_pid) *ret_pid = -1;
    uint32_t flags = acquire_spinlock_noint(&thread.ptr->lock);
    {
        size_t bucket = hash32(pid) % process_children_map.size;
        bool return_immediately = !!(options & WNOHANG);
        children_thread_queue_ll_t* ll = &process_children_map.buckets[bucket];
        uint32_t flags = acquire_spinlock_noint(&ll->lock);
        children_thread_queue_ll_item_t* it = ll->first;
        while (it)
        {
            if (it->data.parent == thread.ptr->pid)
            {
                uint32_t flags = acquire_spinlock_noint(&it->data.children.lock);
                for (size_t i = 0; i < it->data.children.size; i++)
                {
                    thread_ref_t cur = get_thread(it->data.children.data[i]);
                    if (cur.ptr)
                    {
                        uint32_t flags = acquire_spinlock_noint(&cur.ptr->lock);
                        if ((pid <  -1 && cur.ptr->pgid == -pid)
                         || (pid == -1)
                         || (pid ==  0 && cur.ptr->pgid == thread.ptr->pgid)
                         || (pid >   0 && cur.ptr->pid  == pid))
                        {
                            if (cur.ptr->state == TS_DEAD)
                            {
                                if (wstatus) *wstatus = cur.ptr->return_code;
                                if (ret_pid) *ret_pid = cur.ptr->pid;
                                return_immediately = true;
                                // reap
                                thread_queue_remove_pid(&dead_threads_queue, thread.ptr->pid);
                                remove_thread(thread.ptr->pid);
                            }
                            else if ((options & WCONTINUED) && cur.ptr->continued_since_wait)
                            {
                                if (wstatus) *wstatus = 0xffff;
                                if (ret_pid) *ret_pid = cur.ptr->pid;
                                cur.ptr->continued_since_wait = false;
                                return_immediately = true;
                            }
                            else if ((options & WUNTRACED) && cur.ptr->continued_since_wait)
                            {
                                if (wstatus) *wstatus = 0x7f;
                                if (ret_pid) *ret_pid = cur.ptr->pid;
                                cur.ptr->stopped_since_wait = false;
                                return_immediately = true;
                            }
                        }
                        release_spinlock_noint(&cur.ptr->lock, flags);
                    }
                    thread_delete_ref(&cur);
                }
                release_spinlock_noint(&it->data.children.lock, flags);
                break;
            }
            it = it->next;
        }
        release_spinlock_noint(&ll->lock, flags);
        if (return_immediately)
        {
            release_spinlock_noint(&thread.ptr->lock, flags);
            return 0;
        }
    }
    thread.ptr->wait_options = options;
    thread.ptr->wait_pid = pid;
    thread.ptr->wait_options = options;
    thread.ptr->wait_pgid = thread.ptr->pgid;
    bool ign = __move_thread(thread, &waiting_threads_queue, TS_WAITING);
    release_spinlock_noint(&thread.ptr->lock, flags);
    ASSUME(!CPU_INFO.preempt_disable_depth);
    switch_task();
    if (wstatus) *wstatus = thread.ptr->wait_ret_status;
    if (ret_pid) *ret_pid = thread.ptr->wait_ret_pid;
    return 0;
}

