#include "multitasking/thread.h"
#include <util/ll.h>
#include <multitasking/thread_map.h>

process_map_t process_map;

void init_process_map(void)
{
    process_map.size = 32768;
    process_map.buckets = malloc(process_map.size * sizeof(process_map.buckets[0]));
    ASSERT(process_map.buckets);
    for (size_t i = 0; i < process_map.size; i++)
        process_map.buckets[i] = thread_ptr_ll_init;
}

void add_thread(pid_t pid, thread_ref_t thread)
{
    (void)pid;
    (void)thread;
    abort();
}
thread_ref_t get_thread(pid_t pid)
{
    (void)pid;
    return (thread_ref_t){ NULL };
}

