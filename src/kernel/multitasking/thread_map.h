#pragma once

#include <abi-bits/pid_t.h>
#include <multitasking/thread.h>
#include <stddef.h>
#include <util/ll.h>

typedef thread_t* thread_ptr;
// Terrible design
// TODO: Modify ll implementation like for vectors to allow for different types and names
DEFINE_LL_INCL(thread_ptr)

// Hashmap that matches a pid to a tcb
// Inspired by bzt's idea on the osdev forums
// That way thread queues only keep track of pids
// It might improve cache locality in cases where
// we only iterate the pids, though i'm not sure
// if it would perform better/worse than a more
// traditional linked list approach
static struct
{
    size_t size;
    thread_ptr_ll_t buckets[];
} process_map;

thread_ref_t get_thread(pid_t pid);
