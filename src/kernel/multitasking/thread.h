#pragma once

#include <stdint.h>
#include <vfs/open_file_descriptor_vector_def.h>

// keep this a multiple of 8 for packing reasons
#define THREAD_NAME_MAX 64

typedef struct thread thread_t;
typedef struct thread
{
    // NOTE: Keep this organized for my own sake
    
    // task metadata
    char name[THREAD_NAME_MAX];

    // context switch related stuff
    uint64_t rsp, cr3;
    uint64_t fs_base, gs_base;

    // other stuff
    open_file_descriptor_vector_t open_file_table;

    // intrusive linked list
    // NOTE: In this design, a task can (more like should really)
    //       only be in a single linked list at a time
    thread_t* next;
} thread_t;

extern const uint64_t task_rsp_offset;
extern const uint64_t task_cr3_offset;
