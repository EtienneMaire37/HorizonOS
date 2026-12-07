#include <hashmap.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <util/assert.h>
#include <hash.h>
#include <ll.h>

DEFINE_LL_IMPL(hashmap_item, NULL, NULL, NULL)

hashmap_t* hashmap_create(size_t cap)
{
	size_t items = cap / sizeof(hashmap_item_t);
    hashmap_t* hmp = (hashmap_t*)calloc(1, sizeof(hashmap_t) + items * sizeof(hashmap_item_t*));
    ASSERT(hmp);
    hmp->items = items;
    return hmp;
}

void* hashmap_set_item(hashmap_t* hmp, uint64_t key, void* value)
{
	ASSERT(hmp);
	ll_t* ll = &hmp->data[hash64(key) % hmp->items];
	uint32_t flags = acquire_spinlock_noint(&ll->lock);
	ll_item_t* it = ll->first;
	while (it)
	{
		if (((hashmap_item_t*)it->data)->key == key)
		{
			void* old = ((hashmap_item_t*)it->data)->value;
			((hashmap_item_t*)it->data)->value = value;
			release_spinlock_noint(&ll->lock, flags);
			return old;
		}
		it = it->next;
	}
	release_spinlock_noint(&ll->lock, flags);
	goto new_item;

new_item:
	;
	hashmap_item_t* item = (hashmap_item_t*)malloc(sizeof(hashmap_item_t));
	ASSERT(item);
	item->key = key;
	item->value = value;

	ll_push_front(ll, item);
	return NULL;
}

void* hashmap_remove_item(hashmap_t* hmp, uint64_t key)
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
			void* old = item->value;
			__ll_remove(ll, item);
			release_spinlock_noint(&ll->lock, flags);
			return old;
		}
		it = it->next;
	}
	release_spinlock_noint(&ll->lock, flags);
	return NULL;
}

