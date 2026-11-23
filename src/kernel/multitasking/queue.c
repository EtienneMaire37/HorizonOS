#include "queue.h"

thread_ll_t dead_tasks = LL_INIT;
thread_ll_t reapable_tasks = LL_INIT;
thread_ll_t waitpid_tasks = LL_INIT;
thread_ll_t forked_tasks = LL_INIT;
thread_ll_t stopped_tasks = LL_INIT;
thread_ll_t waiting_for_stdin_tasks = LL_INIT;
thread_ll_t waiting_for_time_tasks = LL_INIT;

DEFINE_LL_IMPL(thread, thread_dup_strong_ref, thread_delete_strong_ref, thread_compare_ref)
