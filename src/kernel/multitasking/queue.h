#pragma once

#include "thread_def.h"

typedef thread_strong_ref_t thread;
DEFINE_LL_INCL(thread)

extern thread_ll_t dead_tasks,
                   reapable_tasks,
                   waitpid_tasks,
                   forked_tasks,
                   stopped_tasks,
                   _waiting_for_stdin_tasks,
                   waiting_for_time_tasks;
