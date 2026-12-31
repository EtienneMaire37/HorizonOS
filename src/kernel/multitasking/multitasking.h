#pragma once

#include <multitasking/poll.h>
#include <multitasking/queue.h>
#include <multitasking/thread.h>

extern bool multitasking;

extern thread_ref_t current_thread;

// queues
extern thread_queue_t runnable_threads_queue, stopped_threads_queue, waiting_threads_queue, dead_threads_queue, reapable_threads_queue;
extern poll_context_ll_t poll_queue;

void multitasking_init(void);
void multitasking_start(void);
pid_t generate_pid(void);

extern void ___context_switch_registers_and_vas(thread_t* old_tcb, thread_t* next_tcb);
extern void iretq_instruction(void);
void context_switch(thread_t* old_tcb, thread_t* next_tcb);
void switch_task_end(thread_t* next);
void context_switch_end(thread_t* next);
void context_switch_and_switch_task_end(thread_t* prev, thread_t* next);
void switch_task(void);

thread_ref_t run_kernel_thread(const char* name, void (*func)(void));
