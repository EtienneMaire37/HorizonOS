#include <multitasking/kernel_threads.h>
#include <cpu/util.h>
#include <time/time.h>
#include <stdbool.h>
#include <stdio.h>

// me when the kernel has a celeste reference
void __attribute__((noreturn)) test_function(void)
{
    while ((volatile bool)true)
    {
        printf("Hello from test thread!\n");
        ksleep(200 * PRECISE_MILLISECONDS);
    }
    __builtin_unreachable();
}

void __attribute__((noreturn)) test_function2(void)
{
    while ((volatile bool)true)
    {
        printf("Hello from test thread 2!\n");
        ksleep(PRECISE_MILLISECONDS / 3);
    }
    __builtin_unreachable();
}

