#include <multicore/spinlock.h>
#include <multitasking/thread.h>
#include <multitasking/thread_map.h>
#include <multitasking/multitasking.h>
#include <multitasking/scheduler.h>
#include <multitasking/poll.h>

thread_ref_t schedule(void)
{
    while (true)
    {
        LOG(TRACE, "schedule.loop:");
        LOG(TRACE, "runnable_threads_queue:");
        LOG(TRACE, "{");
        uint32_t _flags = acquire_spinlock_noint(&runnable_threads_queue.lock);
        for (size_t i = 0; i < runnable_threads_queue.size; i++)
            LOG(TRACE, "    %d%s", runnable_threads_queue.data[i], i == runnable_threads_queue.size - 1 ? "" : ",");
        release_spinlock_noint(&runnable_threads_queue.lock, _flags);
        _flags = acquire_spinlock_noint(&poll_queue.lock);
        LOG(TRACE, "}");
        
        LOG(TRACE, "poll_queue:");
        LOG(TRACE, "{");
        poll_context_ll_item_t* it = poll_queue.first;
        while (it)
        {
            LOG(TRACE, "    %d%s", it->data.pid, !it->next ? "" : ",");
            it = it->next;
        }
        release_spinlock_noint(&poll_queue.lock, _flags);
        LOG(TRACE, "}");


        uint32_t flags = acquire_spinlock_noint(&runnable_threads_queue.lock);
        pid_t pid = runnable_threads_queue.data && runnable_threads_queue.size > 0 ? runnable_threads_queue.data[0] : -1;
        if (pid == -1)
        {
            LOG(TRACE, "No thread in runnable queue");
            release_spinlock_noint(&runnable_threads_queue.lock, flags);
            return (thread_ref_t){ NULL };
        }
        for (ssize_t i = 0; i < (ssize_t)runnable_threads_queue.size - 1; i++)
            runnable_threads_queue.data[i] = runnable_threads_queue.data[i + 1];
        __vector_pid_pop_back(&runnable_threads_queue);
        release_spinlock_noint(&runnable_threads_queue.lock, flags);
        thread_ref_t thread = get_thread(pid);
        if (!thread.ptr) continue;
        flags = acquire_spinlock_noint(&thread.ptr->lock);
        LOG(TRACE, "Found candidate to run \"%s\"", thread.ptr->name);
        if (thread.ptr->state != TS_RUNNABLE)
        {
            LOG(TRACE, "Not runnable");
            release_spinlock_noint(&thread.ptr->lock, flags);
            thread_delete_ref(&thread);
            continue;
        }
        if (thread.ptr->running && thread.ptr != current_thread.ptr)
        {
            LOG(TRACE, "Already running");
            thread.ptr->queue = NULL;
            bool ign = __move_thread(thread, &runnable_threads_queue, TS_RUNNABLE);
            release_spinlock_noint(&thread.ptr->lock, flags);
            thread_delete_ref(&thread);
            continue;
        }
        thread.ptr->queue = NULL;
        thread.ptr->running = true;
        release_spinlock_noint(&thread.ptr->lock, flags);
        return thread;
    }
}

