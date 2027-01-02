#include <multicore/spinlock.h>
#include <multitasking/thread.h>
#include <multitasking/thread_map.h>
#include <multitasking/queue.h>
#include <multitasking/multitasking.h>
#include <time/time.h>
#include <util/hash.h>
#include <abi-bits/errno.h>
#include <multitasking/futex.h>
#include <stdint.h>
#include <util/assert.h>
#include <paging/paging.h>
#include <cpu/memory.h>

DEFINE_LL_IMPL(futex_thread_queue, NULL, NULL, NULL)

futex_map_t futex_map;

futex_trace_t futex_get_trace(const int* futex, uint64_t cr3)
{
    uintptr_t address = (uintptr_t)futex;
    if (address < CANONICAL_ADDRESS_HOLE_START)
        return ((uint128_t)cr3 << 64) | address;
    ASSUME(address >= CANONICAL_ADDRESS_HOLE_END);
    return address;
}

int futex_wait(int* ptr, int expected)
{
    ASSUME(futex_map.buckets);
    if ((uintptr_t)ptr & 0b11) return EINVAL;
    futex_trace_t futex = futex_get_trace(ptr, (uintptr_t)get_cr3());
    size_t bucket = hash32(futex) % futex_map.size;
    futex_thread_queue_ll_t* ll = &futex_map.buckets[bucket];
    uint32_t ll_flags = acquire_spinlock_noint(&ll->lock);
    if (__atomic_load_n(ptr, __ATOMIC_ACQUIRE) != expected)
    {
        release_spinlock_noint(&ll->lock, ll_flags);
        return 0;
    }
    uint32_t thread_flags = acquire_spinlock_noint(&current_thread.ptr->lock);
    futex_thread_queue_ll_item_t* it = ll->first;
    while (it)
    {
        if (it->data.futex == futex)
        {
            bool ignore = __move_thread(current_thread, &it->data.queue, TS_FWAITING);
            goto end;
        }
        it = it->next;
    }
    __futex_thread_queue_ll_push_front(ll, (futex_thread_queue){ .futex = futex, .queue = { 0, 0, NULL, SPINLOCK_NOINT_INIT } });
    bool ignore = __move_thread(current_thread, &ll->first->data.queue, TS_FWAITING);
end:
    release_spinlock_noint(&current_thread.ptr->lock, thread_flags);
    release_spinlock_noint(&ll->lock, ll_flags);
    return 0;
}
int futex_wake(int* ptr, int num)
{
    ASSUME(futex_map.buckets);
    if ((uintptr_t)ptr & 0b11) return -EINVAL;
    futex_trace_t futex = futex_get_trace(ptr, (uintptr_t)get_cr3());
    size_t bucket = hash32(futex) % futex_map.size;
    futex_thread_queue_ll_t* ll = &futex_map.buckets[bucket];
    uint32_t ll_flags = acquire_spinlock_noint(&ll->lock);
    futex_thread_queue_ll_item_t* it = ll->first;
    int ret = 0;
    while (it)
    {
        if (it->data.futex == futex)
        {
            for (int i = 0; i < num; i++)
            {
                uint32_t flags = acquire_spinlock_noint(&it->data.queue.lock);
                if ((size_t)i >= it->data.queue.size)
                {
                    release_spinlock_noint(&it->data.queue.lock, flags);
                    break;
                }
                thread_ref_t thread = get_thread(it->data.queue.data[i]);
                release_spinlock_noint(&it->data.queue.lock, flags);
                if (thread.ptr)
                {
                    bool could = move_thread(thread, &runnable_threads_queue, TS_RUNNABLE);
                    thread_delete_ref(&thread);
                    if (could) ret++;
                }
            }
            break;
        }
        it = it->next;
    }
    release_spinlock_noint(&ll->lock, ll_flags);
    return ret;
}

