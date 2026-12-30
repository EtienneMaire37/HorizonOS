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
    thread_kill(current_thread, 0);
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
    thread_kill(current_thread, 0);
    __builtin_unreachable();
}

