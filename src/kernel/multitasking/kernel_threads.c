#include <multitasking/kernel_threads.h>
#include <cpu/util.h>
#include <stdbool.h>
#include <stdio.h>

void __attribute__((noreturn)) test_function(void)
{
    printf("test thread started!\n");
    volatile bool cond = true;
    while (cond)
    {
        printf(".");
        fflush(stdout);
    }
    __builtin_unreachable();
}

