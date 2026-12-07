#pragma once

#include <multitasking/thread.h>

extern thread_t* current_thread;

// queues
extern thread_t* runnable_threads_queue;

extern void context_switch(thread_t* old_tcb, thread_t* next_tcb);
