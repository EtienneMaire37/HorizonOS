#include <util/refcount.h>
#include <multicore/spinlock.h>
#include <multitasking/thread.h>
#include <util/hash.h>
#include <util/ll.h>
#include <multitasking/thread_map.h>

DEFINE_LL_IMPL(thread_ref, thread_copy_ref, thread_delete_ref, NULL)

process_map_t process_map;

void init_process_map(void)
{
    process_map.size = 32768;
    process_map.buckets = malloc(process_map.size * sizeof(process_map.buckets[0]));
    ASSUME(process_map.buckets);
    for (size_t i = 0; i < process_map.size; i++)
        process_map.buckets[i] = thread_ref_ll_init;
}

bool add_thread(thread_ref_t thread)
{
    ASSUME(thread.ptr);
    ASSUME(process_map.buckets);
    size_t bucket = hash32(thread.ptr->pid) % process_map.size;
    bool ret = true;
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

bool swap_thread_pids(thread_ref_t t1, thread_ref_t t2)
{
    ASSUME(t1.ptr);
    ASSUME(t2.ptr);
    FATAL("Not implemented");
}
