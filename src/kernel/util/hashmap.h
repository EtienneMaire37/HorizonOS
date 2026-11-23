#pragma once

#include "ll.h"
#include <stddef.h>
#include <stdint.h>

typedef struct hashmap_item
{
	uint64_t key;
	void* value;
} hashmap_item_t;

typedef struct hashmap
{
    size_t items;
	ll_t data[];
} hashmap_t;

_Static_assert(sizeof(hashmap_t) == (((sizeof(size_t)) + 7) / 8) * 8, "Hashmap size is incorrect");

hashmap_t* hashmap_create(size_t cap);
void* hashmap_set_item(hashmap_t* hmp, uint64_t key, void* value);
void* hashmap_remove_item(hashmap_t* hmp, uint64_t key);
