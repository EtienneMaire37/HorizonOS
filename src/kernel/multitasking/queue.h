#pragma once

#include <abi-bits/pid_t.h>
#include <util/assert.h>
#include <multicore/spinlock.h>
#include <multitasking/thread.h>
#include <util/vector.h>

DEFINE_VECTOR(pid, pid_t)

typedef vector_pid_t thread_queue_t;

// static inline void move_thread(pid_t thread, thread_queue_t* restrict tq1, thread_queue_t* restrict tq2)
// {
// }
