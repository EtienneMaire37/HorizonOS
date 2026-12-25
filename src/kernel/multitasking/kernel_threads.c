#include <hal/generic_timer.h>
#include <cpu/tsc.h>
#include <multitasking/thread.h>
#include <multitasking/kernel_threads.h>
#include <cpu/util.h>
#include <time/time.h>
#include <stdbool.h>
#include <stdio.h>

// me when the kernel has a celeste reference
void __attribute__((noreturn)) test_function1(void)
{
    uint64_t i = 1;
    const generic_timestamp_t base = hal_getmonotonic();
    while ((volatile bool)true)
    {
        printf("Hello from test thread 1!\n");
        // LOG(TRACE, "Hello from thread 1!");
        thread_sleep_until(base + i * milliseconds_to_generic_timestamp(1000) / 5);
        i++;
    }
    __builtin_unreachable();
}

void __attribute__((noreturn)) test_function2(void)
{
    uint64_t i = 1;
    const generic_timestamp_t base = hal_getmonotonic();
    while ((volatile bool)true)
    {
        printf("Hello from test thread 2!\n");
        // LOG(TRACE, "Hello from thread 2!");
        thread_sleep_until(base + i * milliseconds_to_generic_timestamp(1000) / 3);
        i++;
    }
    __builtin_unreachable();
}

