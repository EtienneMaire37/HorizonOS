#pragma once

#include <cpu/cpuid.h>

static inline uint64_t rdtsc(void)
{
    uint32_t eax, edx;
    asm volatile("rdtsc" : "=a"(eax), "=d"(edx) :: "memory");
    return ((uint64_t)edx << 32) | eax;
}
static inline uint64_t rdtscp(uint32_t* pid)
{
    uint32_t eax, edx;
    if (pid)
        asm volatile("rdtscp" : "=a"(eax), "=c"(*pid), "=d"(edx) :: "memory");
    else
        asm volatile("rdtscp" : "=a"(eax), "=d"(edx) :: "memory", "ecx");
    return ((uint64_t)edx << 32) | eax;
}
