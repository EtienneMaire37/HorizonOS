#include <abi-bits/wait.h>
#include <multitasking/multitasking.h>
#include <hal/generic_timer.h>
#include <cpu/tsc.h>
#include <multitasking/thread.h>
#include <multitasking/kernel_threads.h>
#include <cpu/util.h>
#include <time/time.h>
#include <stdbool.h>
#include <stdio.h>

void __attribute__((noreturn)) test_function1(void)
{
    const generic_timestamp_t base = hal_getmonotonic();
    for (int i = 1; i < 10; i++)
    {
        printf("Hello from test thread 1!\n");
        LOG(TRACE, "1");
        thread_sleep_until(base + i * milliseconds_to_generic_timestamp(1000) / 5);
    }
    thread_exit(12);
    __builtin_unreachable();
}

void __attribute__((noreturn)) test_function2(void)
{
    const generic_timestamp_t base = hal_getmonotonic();
    for (int i = 1; i < 10; i++)
    {
        printf("Hello from test thread 2!\n");
        LOG(TRACE, "2");
        thread_sleep_until(base + i * milliseconds_to_generic_timestamp(1000) / 3);
    }
    thread_exit(-15);
    __builtin_unreachable();
}

void __attribute__((noreturn)) test_function3(void)
{
    int wstatus;
    pid_t pid;
    int ret = thread_wait4(current_thread, 1, &wstatus, 0, NULL, &pid);
    if (ret == 0)
    {
        if (WIFEXITED(wstatus))
            printf("Thread %d returned with return code %d\n", pid, WEXITSTATUS(wstatus));
        else
            printf("Thread %d was terminated with exit code %#x\n", pid, wstatus);
    }
    else
        pstrerror(ret, "wait4 failed with code");
    thread_exit(0);
    __builtin_unreachable();
}

void __attribute__((noreturn)) test_function4(void)
{
    int wstatus;
    pid_t pid;
    int ret = thread_wait4(current_thread, 2, &wstatus, 0, NULL, &pid);
    if (ret == 0)
    {
        if (WIFEXITED(wstatus))
            printf("Thread %d returned with return code %d\n", pid, WEXITSTATUS(wstatus));
        else
            printf("Thread %d was terminated with exit code %#x\n", pid, wstatus);
    }
    else
        pstrerror(ret, "wait4 failed with code");
    thread_exit(0);
    __builtin_unreachable();
}

