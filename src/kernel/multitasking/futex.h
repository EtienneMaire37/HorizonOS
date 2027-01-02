#pragma once

#include <util/int128.h>
#include <multitasking/queue.h>
#include <sys/time.h>
#include <util/ll.h>

typedef uint128_t futex_trace_t;

typedef struct
{
    futex_trace_t futex;
    thread_queue_t queue;
} futex_thread_queue;

DEFINE_LL_INCL(futex_thread_queue)

typedef struct
{
    size_t size;
    futex_thread_queue_ll_t* buckets;
} futex_map_t;

extern futex_map_t futex_map;

int futex_wait(int* ptr, int expected);
int futex_wake(int* ptr, int num);
