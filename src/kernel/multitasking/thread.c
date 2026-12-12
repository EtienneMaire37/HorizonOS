#include <multitasking/queue.h>
#include <vfs/open_file_descriptor_vector.h>
#include <multicore/spinlock.h>
#include <multitasking/thread.h>
#include <fpu/fpu.h>
#include <stdlib.h>

const uint64_t task_rsp_offset = offsetof(thread_t, rsp);
const uint64_t task_cr3_offset = offsetof(thread_t, cr3);

void ___thread_free(thread_ref_t ref)
{
    thread_t* ptr = ref.ptr;
    ASSERT(ptr);
    fpu_state_destroy(&ptr->fpu_state);
    ofdv_closeall(&ptr->open_file_table);
    free(ptr);
}

void thread_delete_ref(thread_ref_t* ref)
{
    if (!ref) return;
    if (!ref->ptr) return;
    uint32_t flags = acquire_spinlock_noint(&ref->ptr->lock);
    if (ref->ptr->refcount-- <= 0)
        ___thread_free(*ref);
    else
        release_spinlock_noint(&ref->ptr->lock, flags);
    ref->ptr = NULL;
}

bool is_thread_state_transition_allowed(thread_state_t from, thread_state_t to)
{
    if ((from == TS_DEAD || from == TS_REAPABLE) && to != TS_REAPABLE) return false;
    return false;
}

bool __move_thread(thread_ref_t ref, thread_queue_t* tq, thread_state_t state)
{
    thread_t* thread = ref.ptr;
    ASSERT(thread);
    if (!is_thread_state_transition_allowed(thread->state, state))
        return false;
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
    ASSERT(thread);
    uint32_t flags = acquire_spinlock_noint(&thread->lock);
    bool ret = __move_thread(ref, tq, state);
    release_spinlock_noint(&thread->lock, flags);
    return ret;
}
