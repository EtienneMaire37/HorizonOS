#pragma once

#include <sys/poll.h>
#include <util/ll.h>
#include <sys/types.h>

typedef struct
{
    pid_t pid;
    struct pollfd* fds;
    nfds_t nfds;
    generic_timestamp_t deadline;
} poll_context;

DEFINE_LL_INCL(poll_context)

extern poll_context_ll_t poll_queue;
