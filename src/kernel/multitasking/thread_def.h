#pragma once

#include <sys/types.h>
#include "../time/time.h"
#include "../vfs/vnode_ref.h"
#include "../vfs/open_file_descriptor_vector_def.h"
#include "tq_ll.h"

#define THREAD_NAME_MAX 64
#define NUM_SIGNALS     (SIGRTMAX + 1)

typedef enum
{
    TS_RUNNABLE = 0,
    TS_STOPPED,
    TS_POLLING,
    TS_BLOCKED,
    TS_DEAD
} thread_state_t;

typedef struct thread
{
    spinlock_noint_t lock;
    
    struct sigaction sig_act_array[NUM_SIGNALS];
    open_file_descriptor_vector_t open_file_table;

    char name[THREAD_NAME_MAX];

    tq_ptr_ll_t poll_tqs;
    thread_state_t state;

    precise_time_t timeout_deadline;

    uint32_t return_value;

    uid_t ruid, euid, suid;
    gid_t rgid, egid, sgid;

    mode_t umask;

    uint64_t pending_signal_handler;
    int pending_signal_number;

    sigset_t sig_pending, sig_mask;
    bool sig_pending_user_space;

    // * waitpid shenanigans
    pid_t wait_pid, waitpid_ret, pgid_on_waitpid;
    int waitpid_flags;
    uint32_t wstatus;

    pid_t forked_pid;

    void* queue;

    uint8_t ring;
    pid_t pid, ppid, pgid, sid;
    bool system_task;    // * Allow causing kernel panics (temporary hack, TODO: remove this)

    // TODO: Add a per process root
    vnode_strong_ref_t cwd;
    uint8_t* fpu_state;

    uint16_t stored_cpu_ticks, current_cpu_ticks;   // * In milliseconds

    uint64_t rsp, cr3;
    uint64_t fs_base, gs_base;

    bool can_be_killed; // * Probably shouldn't kill tasks when in a critical section of the kernel
    bool waiting_for_kill;
    int waiting_for_kill_ret;
} thread_t;

DEFINE_REFCOUNT_INC1(thread)

typedef struct
{
    
} thread_create_params_t;

DEFINE_REFCOUNT_INC2(thread, thread_create_params_t)

void ___thread_free(thread_strong_ref_t ofd);
thread_t* ___thread_create(thread_create_params_t params);

extern const uint64_t task_rsp_offset;
extern const uint64_t task_cr3_offset;

extern void syscall_handler();

#define TASK_STACK_PAGES            0x400       // * 4MB
#define TASK_KERNEL_STACK_PAGES     0x20        // * 128KB

#define TASK_STACK_TOP_ADDRESS              0x800000000000
#define TASK_STACK_BOTTOM_ADDRESS           (TASK_STACK_TOP_ADDRESS - 0x1000 * TASK_STACK_PAGES)
#define TASK_KERNEL_STACK_TOP_ADDRESS       TASK_STACK_BOTTOM_ADDRESS
#define TASK_KERNEL_STACK_BOTTOM_ADDRESS    (TASK_KERNEL_STACK_TOP_ADDRESS - 0x1000 * TASK_KERNEL_STACK_PAGES)

#define TASK_SWITCH_DELAY 10 // ms
#define TASK_SWITCHES_PER_SECOND (1000 / TASK_SWITCH_DELAY)
