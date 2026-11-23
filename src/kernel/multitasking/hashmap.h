#pragma once

#include "queue.h"
#include "../util/hashmap.h"
#include "../util/hash.h"
#include <stdlib.h>

static inline void tq_hashmap_push_back(hashmap_t* hmp, uint64_t key, thread_strong_ref_t thread)
{
	ASSERT(hmp);
	ll_t* ll = &hmp->data[hash64(key) % hmp->items];
	uint32_t flags = acquire_spinlock_noint(&ll->lock);
	ll_item_t* it = ll->first;
	while (it)
	{
		hashmap_item_t* item = it->data;
		if (item->key == key)
		{
            thread_queue_push_back(item->value, thread);
			release_spinlock_noint(&ll->lock, flags);
			return;
		}
		it = it->next;
	}
	release_spinlock_noint(&ll->lock, flags);
    thread_queue_t* tq = malloc(sizeof(thread_queue_t));
    *tq = TQ_INIT;
    thread_queue_push_back(tq, thread);
    hashmap_set_item(hmp, key, tq);

}

static inline void tq_hashmap_remove(hashmap_t* hmp, uint64_t key, thread_strong_ref_t thread)
{
	ll_t* ll = &hmp->data[hash64(key) % hmp->items];
	uint32_t flags = acquire_spinlock_noint(&ll->lock);
	ll_item_t* it = ll->first;
	while (it)
	{
		hashmap_item_t* item = it->data;
		if (item->key == key)
		{
            thread_queue_remove(item->value, thread);
			release_spinlock_noint(&ll->lock, flags);
			return;
		}
		it = it->next;
	}
	release_spinlock_noint(&ll->lock, flags);
}

static inline void tq_hashmap_log(hashmap_t* hmp)
{
    LOG(INFO, "{");
	if (!hmp) goto end;
	for (size_t i = 0; i < hmp->items; i++)
	{
		if (hmp->data[i])
		{
			ll_item_t* it = hmp->data[i];
			do
			{
				hashmap_item_t* item = (hashmap_item_t*)it->data;
				LOG(INFO, "\t%#" PRIx64 ": {", item->key);
                thread_queue_t* tq = item->value;
                thread_queue_item_t* tq_it = *tq;
                if (tq && *tq)
                {
                    do
                    {
                        thread_t* thread = tq_it->data;
                        CONTINUE_LOG(INFO, "%p", thread);
                        if (thread)
                            CONTINUE_LOG(INFO, " : { .name = \"%s\", .pid = %d, .ppid = %d, .pgid = %d }", thread->name, thread->pid, thread->ppid, thread->pgid);
                        CONTINUE_LOG(INFO, "%s", tq_it->next == *tq ? "" : ", ");
                        tq_it = tq_it->next;
                    } while (tq_it != *tq);
                }
                CONTINUE_LOG(INFO, "}, ");
				it = it->next;
			} while (it != hmp->data[i]);
		}
	}
end:
	LOG(INFO, "}");
}

static inline void thread_hashmap_log(hashmap_t* hmp)
{
    LOG(INFO, "{");
	if (!hmp) goto end;
	for (size_t i = 0; i < hmp->items; i++)
	{
		if (hmp->data[i])
		{
			ll_item_t* it = hmp->data[i];
			do
			{
				hashmap_item_t* item = (hashmap_item_t*)it->data;
				LOG(INFO, "\t%#" PRIx64, item->key);
                thread_t* thread = item->value;
                if (thread)
                    CONTINUE_LOG(INFO, ": { .name = \"%s\", .pid = %d, .ppid = %d, .pgid = %d }", thread->name, thread->pid, thread->ppid, thread->pgid);
                CONTINUE_LOG(INFO, ",");
				it = it->next;
			} while (it != hmp->data[i]);
		}
	}
end:
	LOG(INFO, "}");
}
