#pragma once

#include <cpu/cpu_info.h>
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <cpu/msr.h>

typedef struct per_cpu_data
{
    per_cpu_data_t* self;
    uint64_t user_rsp;
    uint64_t kernel_rsp;
    cpuid_info_t cpu_info;
} per_cpu_data_t;

static inline void wrfsbase(uint64_t address, bool fsgsbase)
{
    if (fsgsbase)
        asm volatile("wrfsbase rax" :: "a"(address));
    else
        wrmsr(IA32_FS_BASE_MSR, address);
}

static inline void wrgsbase(uint64_t address, bool fsgsbase)
{
    if (fsgsbase)
        asm volatile("wrgsbase rax" :: "a"(address));
    else
        wrmsr(IA32_GS_BASE_MSR, address);
}

// slower implementation but doesn't require cpuid checks
// should only be used one time to setup the cpu info structure
static inline void safe_wrgsbase(uint64_t address)
{
    wrmsr(IA32_GS_BASE_MSR, address);
}

static inline uint64_t rdfsbase(bool fsgsbase)
{
    if (fsgsbase)
    {
        uint64_t address;
        asm volatile("rdfsbase rax" : "=a"(address));
        return address;
    }
    return rdmsr(IA32_FS_BASE_MSR);
}

static inline uint64_t rdgsbase(bool fsgsbase)
{
    if (fsgsbase)
    {
        uint64_t address;
        asm volatile("rdgsbase rax" : "=a"(address));
        return address;
    }
    return rdmsr(IA32_GS_BASE_MSR);
}

#define log_segbase()   LOG(INFO, "FS BASE: %#016" PRIx64 " GS BASE: %#016" PRIx64 " KERNEL GS BASE: %#016" PRIx64, rdfsbase(CPU_INFO.fsgsbase), rdgsbase(CPU_INFO.fsgsbase), rdmsr(IA32_KERNEL_GS_BASE_MSR))
