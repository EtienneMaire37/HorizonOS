#pragma once

#include <abi-bits/errno.h>
#include <int/int.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdbool.h>
#include <paging/paging.h>

#define SC_ARG0()
#define SC_ARG1(t1) \
    t1 arg1 = (t1)registers->rbx;
#define SC_ARG2(t1, t2) \
    SC_ARG1(t1) \
    t2 arg2 = (t2)registers->rdx;
#define SC_ARG3(t1, t2, t3) \
    SC_ARG2(t1, t2) \
    t3 arg3 = (t3)registers->rsi;
#define SC_ARG4(t1, t2, t3, t4) \
    SC_ARG3(t1, t2, t3) \
    t4 arg4 = (t4)registers->rdi;
#define SC_ARG5(t1, t2, t3, t4, t5) \
    SC_ARG4(t1, t2, t3, t4) \
    t5 arg5 = (t5)registers->r8;
#define SC_ARG6(t1, t2, t3, t4, t5, t6) \
    SC_ARG5(t1, t2, t3, t4, t5) \
    t6 arg6 = (t6)registers->r9;

#define SC_ARGS_SELECT(count, ...) SC_ARG##count(__VA_ARGS__)

#define SC_RET0         registers->rax
#define SC_RET1         registers->rbx
#define SC_RET2         registers->rdx

#define sc_ret(n)       SC_RET##n
#define sc_ret_errno    SC_RET0

#define sc_case(syscall_id, argc, ...) } \
    case syscall_id: \
    { \
        SC_ARGS_SELECT(argc, __VA_ARGS__) \
        sc_ret_errno = 0;

#ifdef LOG_SYSCALLS
#define SC_LOG(...)         do { LOG(TRACE, "[pid = %d] ", current_thread->pid); CONTINUE_LOG(TRACE, __VA_ARGS__); } while (0)
#else
#define SC_LOG(fmt, ...)    {}
#endif

static inline int sc_validate_range(void* ptr, size_t bytes)
{
    uintptr_t addr = (uintptr_t)ptr;
    intptr_t offset = bytes;
    if (addr >= CANONICAL_ADDRESS_HOLE_START || bytes >= CANONICAL_ADDRESS_HOLE_START
        || addr + bytes >= CANONICAL_ADDRESS_HOLE_START)
        return EFAULT;
    return 0;
}

#define sc_validate_ptr(ptr) sc_validate_range(ptr, sizeof(*ptr))

extern void syscall_handler(void);

void task_handle_signal_to_userspace(interrupt_registers_t* registers);
