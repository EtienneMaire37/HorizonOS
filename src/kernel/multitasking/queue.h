#pragma once

#include <util/assert.h>
#include <multicore/spinlock.h>
#include <multitasking/thread.h>

typedef struct
{
    thread_t* data;
    spinlock_noint_t lock;
} thread_queue_t;

// TODO: I had this cool idea where if you always sort the threads in any given thread queue
//       by address you could make some operations O(log n)
static inline void move_thread(thread_t* thread, thread_queue_t* restrict tq1, thread_queue_t* restrict tq2)
{
    // this check is kinda broken because of restrict but idk why i would ever pass NULL to this function
    ASSERT(tq1 && tq2);
    // Order the locking to fix race conditions
    bool order = (uintptr_t)tq1 < (uintptr_t)tq2;
    uint32_t flags1 = acquire_spinlock_noint(&(order ? tq1 : tq2)->lock);
    uint32_t flags2 = acquire_spinlock_noint(&(order ? tq2 : tq1)->lock);
    thread_t* it = tq1->data;
    while (it)
    {
        if (it == thread)
        {
            thread->next = tq2->data;
            tq2->data = thread;
            break;
        }
        it = it->next;
    }
    release_spinlock_noint(&(order ? tq2 : tq1)->lock, flags2);
    release_spinlock_noint(&(order ? tq1 : tq2)->lock, flags1);
}
