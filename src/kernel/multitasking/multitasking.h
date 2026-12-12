#pragma once

#include <multitasking/queue.h>
#include <multitasking/thread.h>

extern thread_ref_t current_thread;

// queues
extern thread_queue_t runnable_threads_queue;

void multitasking_init(void);
void multitasking_start(void);

extern void ___context_switch_registers_and_vas(thread_t* old_tcb, thread_t* next_tcb);
void context_switch(thread_t* old_tcb, thread_t* next_tcb);
void switch_task(void);

thread_ref_t run_kernel_thread(const char* name, void (*func)(void));
