
#pragma once

#include "queue.h"
#include <stddef.h>
#include <stdint.h>

typedef struct hashmap_item
{
	uint64_t key;
	void* value;
	struct hashmap_item* next;
} hashmap_item_t;

typedef struct hashmap
{
    size_t items;
	hashmap_item_t* data;
	spinlock_noint_t lock;
} hashmap_t;

void hashmap_log(hashmap_t* hmp);

hashmap_t* hashmap_create(size_t cap);
void hashmap_destroy(hashmap_t* hmp);
void hashmap_set_item(hashmap_t* hmp, uint64_t key, void* value);
void hashmap_remove_item(hashmap_t* hmp, uint64_t key);
void* hashmap_get_item(hashmap_t* hmp, uint64_t key);
