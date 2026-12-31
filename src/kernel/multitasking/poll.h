#pragma once

#include <sys/poll.h>
#include <util/ll.h>
#include <sys/types.h>

typedef struct
{
    generic_timestamp_t deadline;
    struct pollfd* fds;
    pid_t pid;
    nfds_t nfds;
} poll_context;

DEFINE_LL_INCL(poll_context)

void poll_queue_remove_by_pid(pid_t pid);
