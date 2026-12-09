#pragma once

#include <multicore/spinlock.h>
#include <stdint.h>
#include <vfs/open_file_descriptor_vector_def.h>

// keep this a multiple of 8 for packing reasons
#define THREAD_NAME_MAX 64

typedef struct thread thread_t;
typedef struct thread
{
    // NOTE: Keep this organized for my own sake
    // synchronization
    spinlock_noint_t lock;
    
    // task metadata
    char name[THREAD_NAME_MAX];

    // context switch related stuff
    uint64_t rsp, cr3;
    uint64_t fs_base, gs_base;
    uint8_t* fpu_state;

    // other stuff
    open_file_descriptor_vector_t open_file_table;

    int refcount;
} thread_t;

typedef struct
{
    _Atomic(thread_t*) ptr;
} thread_ref_t;

extern const uint64_t task_rsp_offset;
extern const uint64_t task_cr3_offset;

void thread_delete_ref(thread_ref_t* ref);
