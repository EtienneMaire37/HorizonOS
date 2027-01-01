#pragma once

#include <abi-bits/pid_t.h>
#include <multitasking/thread.h>
#include <stddef.h>
#include <util/ll.h>

typedef thread_ref_t thread_ref;
typedef struct
{
    pid_t parent;
    thread_queue_t children;
} children_thread_queue;
// Terrible design
// TODO: Modify ll implementation to allow for different types and names like it is done for vectors
DEFINE_LL_INCL(thread_ref)
DEFINE_LL_INCL(children_thread_queue)

// Hashmap that matches a pid to a tcb
// Inspired by bzt's idea on the osdev forums
// That way thread queues only keep track of pids
// It might improve cache locality in cases where
// we only iterate the pids, though i'm not sure
// if it would perform better/worse than a more
// traditional linked list approach in general
typedef struct
{
    size_t size;
    thread_ref_ll_t* buckets;
} process_map_t;
typedef struct
{
    size_t size;
    children_thread_queue_ll_t* buckets;
} process_children_map_t;
extern process_map_t process_map;
extern process_children_map_t process_children_map;

void init_process_map(void);
bool add_thread(thread_ref_t thread);
thread_ref_t get_thread(pid_t pid);
void remove_thread(pid_t pid);
bool swap_thread_pids(thread_ref_t t1, thread_ref_t t2);
void __reparent_thread(thread_ref_t thread, pid_t ppid);
void reparent_thread(thread_ref_t thread, pid_t ppid);
