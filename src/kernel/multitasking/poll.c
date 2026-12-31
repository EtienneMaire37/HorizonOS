#include <multicore/spinlock.h>
#include <multitasking/multitasking.h>
#include <util/assert.h>
#include <multitasking/poll.h>
#include <util/ll.h>

DEFINE_LL_IMPL(poll_context, NULL, NULL, NULL)

void poll_queue_remove_by_pid(pid_t pid)
{
    uint32_t flags = acquire_spinlock_noint(&poll_queue.lock);
    // TODO: Sort the list for better performance
    poll_context_ll_item_t* it = poll_queue.first;
    poll_context_ll_item_t** last = &poll_queue.first;
    while (it)
    {
        if (it->data.pid == pid)
        {
            *last = it->next;
            free(it->data.fds);
            free(it);
            return;
        }
        last = &it->next;
        it = it->next;
    }
    release_spinlock_noint(&poll_queue.lock, flags);
}
