#include <multitasking/multitasking.h>

thread_t* current_thread = NULL;

// queues
thread_t* runnable_threads_queue = NULL;
