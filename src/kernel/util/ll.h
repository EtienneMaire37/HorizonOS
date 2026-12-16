
#pragma once

#include <multicore/spinlock.h>
#include <util/memory.h>
#include <stdlib.h>

#define LL_INIT { NULL, SPINLOCK_NOINT_INIT }

#define DEFINE_LL_INCL(type) \
typedef struct type##_ll_item type##_ll_item_t; \
typedef struct type##_ll_item \
{ \
    union \
    { \
        type data; \
        uintptr_t ptr_val; \
    }; \
    type##_ll_item_t* next; \
} type##_ll_item_t; \
typedef struct type##_ll \
{ \
    type##_ll_item_t* first; \
    spinlock_noint_t lock; \
} type##_ll_t; \
static const type##_ll_t type##_ll_init = LL_INIT; \
void type##_ll_push_front(type##_ll_t* ll, type data); \
void __##type##_ll_push_front(type##_ll_t* ll, type data); \
void type##_ll_run(type##_ll_t* ll, void (*run)(type)); \
void type##_ll_remove(type##_ll_t* ll, type data); \
void __##type##_ll_remove(type##_ll_t* ll, type data);

#define DEFINE_LL_IMPL(type, copy, delete, compare) \
static type (*____##type##_ll_copy)(type) = copy; \
static void (*____##type##_ll_delete)(type*) = delete; \
static bool (*____##type##_ll_compare)(type*, type*) = compare; \
void type##_ll_push_front(type##_ll_t* ll, type data) \
{ \
    if (!ll) return; \
    type##_ll_item_t* new_item = (type##_ll_item_t*)malloc(sizeof(type##_ll_item_t)); \
    if (!new_item) abort(); \
    new_item->data = ____##type##_ll_copy ? ____##type##_ll_copy(data) : data; \
    uint32_t flags = acquire_spinlock_noint(&ll->lock); \
    new_item->next = ll->first; \
    ll->first = new_item; \
    release_spinlock_noint(&ll->lock, flags); \
} \
void __##type##_ll_push_front(type##_ll_t* ll, type data) \
{ \
    if (!ll) return; \
    type##_ll_item_t* new_item = (type##_ll_item_t*)malloc(sizeof(type##_ll_item_t)); \
    if (!new_item) abort(); \
    new_item->data = ____##type##_ll_copy ? ____##type##_ll_copy(data) : data; \
    new_item->next = ll->first; \
    ll->first = new_item; \
} \
void type##_ll_run(type##_ll_t* ll, void (*run)(type)) \
{ \
    if (!ll) return; \
    if (!run) return; \
    uint32_t flags = acquire_spinlock_noint(&ll->lock); \
    type##_ll_item_t* it = ll->first; \
    while (it) \
    { \
        run(it->data); \
        it = it->next; \
    } \
    release_spinlock_noint(&ll->lock, flags); \
} \
void __##type##_ll_remove(type##_ll_t* ll, type data) \
{ \
    if (!ll) return; \
    type##_ll_item_t* it = ll->first; \
    type##_ll_item_t** last = &ll->first; \
    while (it) \
    { \
        if (____##type##_ll_compare ? ____##type##_ll_compare(&it->data, &data) : it->ptr_val == read_ptr_at(&data)) \
        { \
            *last = it->next; \
            if (____##type##_ll_delete) ____##type##_ll_delete(&it->data); \
            free(it); \
            return; \
        } \
        last = &it->next; \
        it = it->next; \
    } \
} \
void type##_ll_remove(type##_ll_t* ll, type data) \
{ \
    if (!ll) return; \
    uint32_t flags = acquire_spinlock_noint(&ll->lock); \
    __##type##_ll_remove(ll, data); \
    release_spinlock_noint(&ll->lock, flags); \
}

