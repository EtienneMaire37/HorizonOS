#include <multitasking/kernel_threads.h>
#include <cpu/util.h>
#include <time/time.h>
#include <stdbool.h>
#include <stdio.h>

void __attribute__((noreturn)) test_function(void)
{
    while ((volatile bool)true)
    {
        printf("Hello from test thread!\n");
        ksleep(1 * PRECISE_SECONDS);
    }
    __builtin_unreachable();
}

