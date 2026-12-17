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
    uint64_t i = 0;
    const uint64_t base = rdtsc();
    while ((volatile bool)true)
    {
        printf("Hello from test thread 1!\n");
        thread_sleep_until_tsc(base + i * tsc_cycles_per_second / 5);
        i++;
    }
    __builtin_unreachable();
}

void __attribute__((noreturn)) test_function2(void)
{
    uint64_t i = 0;
    const uint64_t base = rdtsc();
    while ((volatile bool)true)
    {
        printf("Hello from test thread 2!\n");
        thread_sleep_until_tsc(base + i * tsc_cycles_per_second / 3);
        i++;
    }
    __builtin_unreachable();
}

