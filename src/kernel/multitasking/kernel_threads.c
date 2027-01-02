#include <abi-bits/wait.h>
#include <multitasking/multitasking.h>
#include <hal/generic_timer.h>
#include <cpu/tsc.h>
#include <multitasking/thread.h>
#include <multitasking/kernel_threads.h>
#include <multitasking/futex.h>
#include <cpu/util.h>
#include <time/time.h>
#include <stdbool.h>
#include <stdio.h>

static int futex = 0;

void __attribute__((noreturn)) test_function1(void)
{
    printf("Task 1: Waiting on futex\n");
    futex_wait(&futex, 0);
    printf("Task 1: Finished waiting on futex\n");
    thread_exit(0);
    __builtin_unreachable();
}

void __attribute__((noreturn)) test_function2(void)
{
    printf("Task 2: Sleeping for 1 second.\n");
    thread_sleep_until(hal_getmonotonic() + milliseconds_to_generic_timestamp(1000));
    printf("Task 2: Waking task 1\n");
    futex_wake(&futex, 1);
    thread_exit(0);
    __builtin_unreachable();
}

