#include <multitasking/queue.h>
#include <util/refcount.h>
#include <multicore/spinlock.h>
#include <multitasking/thread.h>
#include <util/hash.h>
#include <util/ll.h>
#include <multitasking/thread_map.h>
#include <multitasking/futex.h>

DEFINE_LL_IMPL(thread_ref, thread_copy_ref, thread_delete_ref, NULL)
DEFINE_LL_IMPL(children_thread_queue, NULL, NULL, NULL)

process_map_t process_map;
process_children_map_t process_children_map;

void init_process_map(void)
{
    process_map.size = 32768;
    process_map.buckets = malloc(process_map.size * sizeof(process_map.buckets[0]));
    ASSUME(process_map.buckets);
    for (size_t i = 0; i < process_map.size; i++)
        process_map.buckets[i] = thread_ref_ll_init;
    // -----------
    process_children_map.size = 32768;
    process_children_map.buckets = malloc(process_children_map.size * sizeof(process_children_map.buckets[0]));
    ASSUME(process_children_map.buckets);
    for (size_t i = 0; i < process_children_map.size; i++)
        process_children_map.buckets[i] = children_thread_queue_ll_init;
    // -----------
    futex_map.size = 262144;
    futex_map.buckets = malloc(futex_map.size * sizeof(futex_map.buckets[0]));
    ASSUME(futex_map.buckets);
    for (size_t i = 0; i < futex_map.size; i++)
        futex_map.buckets[i] = futex_thread_queue_ll_init;
}

bool add_thread(thread_ref_t thread)
{
    ASSUME(thread.ptr);
    ASSUME(process_map.buckets);
    ASSUME(process_children_map.buckets);
    bool ret = true;
    {
        size_t bucket = hash32(thread.ptr->pid) % process_map.size;
        thread_ref_ll_t* ll = &process_map.buckets[bucket];
        uint32_t flags = acquire_spinlock_noint(&ll->lock);
        thread_ref_ll_item_t* it = ll->first;
        while (it)
        {
            if (it->data.ptr->pid == thread.ptr->pid)
            {
                ret = false;
                goto end;
            }
            it = it->next;
        }
        __thread_ref_ll_push_front(ll, thread);
    end:
        release_spinlock_noint(&ll->lock, flags);
    }
    {
        size_t bucket = hash32(thread.ptr->pid) % process_children_map.size;
        children_thread_queue_ll_t* ll = &process_children_map.buckets[bucket];
        children_thread_queue data = { thread.ptr->pid, (thread_queue_t){ 0, 0, NULL, SPINLOCK_NOINT_INIT } };
        children_thread_queue_ll_push_front(ll, data);
    }
    return ret;
}
thread_ref_t get_thread(pid_t pid)
{
    size_t bucket = hash32(pid) % process_map.size;
    thread_ref_ll_t* ll = &process_map.buckets[bucket];
    uint32_t flags = acquire_spinlock_noint(&ll->lock);
    thread_ref_ll_item_t* it = ll->first;
    while (it)
    {
        if (it->data.ptr->pid == pid)
        {
            thread_ref_t ref = thread_copy_ref(it->data);
            release_spinlock_noint(&ll->lock, flags);
            return ref;
        }
        it = it->next;
    }
    release_spinlock_noint(&ll->lock, flags);
    return (thread_ref_t){ NULL };
}

void remove_thread(pid_t pid)
{
    // process_map
    {
        size_t bucket = hash32(pid) % process_map.size;
        thread_ref_ll_t* ll = &process_map.buckets[bucket];
        uint32_t flags = acquire_spinlock_noint(&ll->lock);
        thread_ref_ll_item_t* it = ll->first;
        thread_ref_ll_item_t** last = &ll->first;
        while (it)
        {
            if (it->data.ptr->pid == pid)
            {
                *last = it->next;
                thread_delete_ref(&it->data);
                release_spinlock_noint(&ll->lock, flags);
                free(it);
                return;
            }
            last = &it->next;
            it = it->next;
        }
        release_spinlock_noint(&ll->lock, flags);
    }
    // process_children_map
    {
        size_t bucket = hash32(pid) % process_children_map.size;
        children_thread_queue_ll_t* ll = &process_children_map.buckets[bucket];
        uint32_t flags = acquire_spinlock_noint(&ll->lock);
        children_thread_queue_ll_item_t* it = ll->first;
        children_thread_queue_ll_item_t** last = &ll->first;
        while (it)
        {
            if (it->data.parent == pid)
            {
                *last = it->next;
                free(it->data.children.data);
                release_spinlock_noint(&ll->lock, flags);
                free(it);
                return;
            }
            last = &it->next;
            it = it->next;
        }
        release_spinlock_noint(&ll->lock, flags);
    }
}

bool swap_thread_pids(thread_ref_t t1, thread_ref_t t2)
{
    ASSUME(t1.ptr);
    ASSUME(t2.ptr);
    FATAL("Not implemented");
}
void __reparent_thread(thread_ref_t thread, pid_t ppid)
{
    ASSUME(thread.ptr);
    if (thread.ptr->ppid == ppid) return;
    thread_ref_t parent = get_thread(thread.ptr->ppid);
    thread.ptr->ppid = ppid;

    // remove old
    if (parent.ptr)
    {
        size_t bucket = hash32(thread.ptr->pid) % process_children_map.size;
        children_thread_queue_ll_t* ll = &process_children_map.buckets[bucket];
        uint32_t flags = acquire_spinlock_noint(&ll->lock);
        children_thread_queue_ll_item_t* it = ll->first;
        while (it)
        {
            if (it->data.parent == parent.ptr->pid)
            {
                thread_queue_remove_pid(&it->data.children, thread.ptr->pid);
                break;
            }
            it = it->next;
        }
        release_spinlock_noint(&ll->lock, flags);
    }
    thread_delete_ref(&parent);
    // add new
    {
        size_t bucket = hash32(ppid) % process_children_map.size;
        children_thread_queue_ll_t* ll = &process_children_map.buckets[bucket];
        uint32_t flags = acquire_spinlock_noint(&ll->lock);
        children_thread_queue_ll_item_t* it = ll->first;
        while (it)
        {
            if (it->data.parent == ppid)
            {
                thread_queue_add_pid(&it->data.children, thread.ptr->pid);
                break;
            }
            it = it->next;
        }
        release_spinlock_noint(&ll->lock, flags);
    }
}
void reparent_thread(thread_ref_t thread, pid_t ppid)
{
    ASSUME(thread.ptr);
    uint32_t flags = acquire_spinlock_noint(&thread.ptr->lock);
    __reparent_thread(thread, ppid);
    release_spinlock_noint(&thread.ptr->lock, flags);
    
}
