#pragma once

#include <abi-bits/pid_t.h>
#include <util/assert.h>
#include <multicore/spinlock.h>
#include <util/vector.h>

DEFINE_VECTOR(pid, pid_t)

typedef vector_pid_t thread_queue_t;

// A thread can only be in a single thread queue at once which simplifies a bunch of stuff
static inline bool thread_queue_remove_pid(thread_queue_t* queue, pid_t pid)
{
    ASSERT(queue);
    bool ret = false;
    uint32_t flags = acquire_spinlock_noint(&queue->lock);
    for (size_t i = 0; i < queue->size; i++)
    {
        if (pid == *__vector_pid_at(queue, i))
        {
            for (size_t j = i; j < queue->size - 1; j++)
                queue->data[j] = queue->data[j + 1];
            __vector_pid_pop_back(queue);
            ret = true;
            goto end;
        }
    }
end:
    release_spinlock_noint(&queue->lock, flags);
    return ret;
}
static inline void thread_queue_add_pid(thread_queue_t* queue, pid_t pid)
{
    ASSERT(queue);
    vector_pid_push_back(queue, pid);
}
