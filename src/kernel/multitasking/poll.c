#include <util/assert.h>
#include <multitasking/poll.h>
#include <util/ll.h>

DEFINE_LL_IMPL(poll_context, NULL, NULL, NULL)

poll_context_ll_t poll_queue = poll_context_ll_init;
