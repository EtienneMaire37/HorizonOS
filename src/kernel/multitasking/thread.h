#pragma once

#include <cpu/cpu_info.h>
#include <hal/generic_timer.h>
#include <debug/out.h>
#include <stdint.h>
#include <elf.h>
#include <multicore/spinlock.h>
#include <vfs/open_file_descriptor_vector_def.h>
#include <multitasking/queue.h>
#include <sys/poll.h>
#include <sys/wait.h>

// keep this a multiple of 8 for packing reasons
#define THREAD_NAME_MAX 64
#define NUM_SIGNALS     (SIGRTMAX + 1)
#define MAX_TIMESLICE   milliseconds_to_generic_timestamp(20)

typedef enum
{
    TS_RUNNABLE,
    TS_STOPPED,
    TS_WAITING,
    TS_BLOCKED,
    TS_FWAITING,
    TS_DEAD
} thread_state_t;

typedef enum
{
    RING_0 = 0,
    RING_3 = 3
} task_ring_t;

typedef struct thread thread_t;
typedef struct thread
{
    // NOTE: Keep this organized for my own sake
    // TODO: Check whether the performance improvements from having better cache locality by removing padding are worth it
    
    // synchronization
    spinlock_noint_t lock;
    thread_queue_t* queue;

    // task metadata
    char name[THREAD_NAME_MAX];
    task_ring_t ring;
    
    // context switch related stuff
    uint64_t rsp, cr3;
    uint64_t fs_base, gs_base;
    uint8_t* fpu_state;
    per_cpu_data_t* cpu_struct;

    // scheduler related stuff
    thread_state_t state;
    pid_t pid, ppid, pgid;
    bool running;
    generic_timestamp_t timeslice_start_time;

    // system call related stuff
    open_file_descriptor_vector_t open_file_table;
    int poll_ret;
    int return_code;
    pid_t wait_pid, wait_pgid;
    int wait_options;
    pid_t wait_ret_pid;
    int wait_ret_status;
    struct sigaction signal_actions[NUM_SIGNALS];
    bool stopped_since_wait, continued_since_wait;

    // refcount
    int refcount;
} thread_t;

typedef struct
{
    thread_t* ptr;
} thread_ref_t;

extern const uint64_t task_rsp_offset;
extern const uint64_t task_cr3_offset;

void thread_delete_ref(thread_ref_t* ref);
thread_ref_t thread_copy_ref(thread_ref_t ref);
bool __attribute__((warn_unused_result)) __move_thread(thread_ref_t thread, thread_queue_t* tq, thread_state_t state);
bool __attribute__((warn_unused_result)) move_thread(thread_ref_t thread, thread_queue_t* tq, thread_state_t state);

void thread_set_name(thread_ref_t ref, const char* name);
void thread_setup_stack_ex(thread_t* thread,
    uint64_t entry_point, uint64_t ret_rsp, uint64_t rflags,
    uint64_t rbx, uint64_t r12, uint64_t r13, uint64_t r14, uint64_t r15, uint64_t rbp);
void thread_setup_stack(thread_t* thread, uint64_t entry_point);

void thread_stack_push(thread_t* thread, uint64_t value);
void thread_stack_push_auxv(thread_t* thread, Elf64_auxv_t val);

void thread_write_at_address_1b(thread_t* thread, uint64_t address, uint8_t value);
void thread_write_at_aligned_address_8b(thread_t* thread, uint64_t address, uint64_t value);
void thread_write_at_address_8b(thread_t* thread, uint64_t address, uint64_t value);

uint8_t thread_read_at_address_1b(thread_t* thread, uint64_t address);
uint64_t thread_read_at_aligned_address_8b(thread_t* thread, uint64_t address);
uint64_t thread_read_at_address_8b(thread_t* thread, uint64_t address);

// !!! All pointers must point to kernel addresses
void thread_sleep_until(generic_timestamp_t deadline);
int thread_ppoll_until(struct pollfd* fds, nfds_t nfds,
                       generic_timestamp_t deadline,
                       const sigset_t* sigmask);
void thread_send_signal(thread_ref_t thread, int sig);
void thread_exit(int ret);
int thread_wait4(thread_ref_t thread, pid_t pid, int* wstatus, int options, struct rusage* rusage, pid_t* ret_pid);
