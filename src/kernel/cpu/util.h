#pragma once

#include <cpu/cpu_info.h>
#include <cpu/segbase.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include <util/cfunc.h>

typedef uint64_t physical_address_t;
typedef uint64_t virtual_address_t;

#define enable_interrupts()         do { asm volatile ("sti"); } while (0)
#define disable_interrupts()        do { asm volatile ("cli"); } while (0)
// Uses interrupt shadowing to fix race conditions
#define enable_interrupts_and_hlt() do { asm volatile ("sti\n\thlt"); } while (0)

#define hlt()                            do { asm volatile ("hlt"); } while (0)
#define monitor(addr, extensions, hints) do { asm volatile ("monitor" :: "a"(addr), "c"(extensions), "d"(hints)); } while (0)
#define mwait(hints, extensions)         do { asm volatile ("mwait" :: "a"(hints), "c"(extensions)); } while (0)

#define swapgs()                         do { asm volatile ("swapgs"); } while (0)

#define tpause(state, deadline)          do { asm volatile ("tpause %0" :: "r"(state), "a"((deadline) & 0xffffffff), "d"((deadline) >> 32)); } while (0)

#define mfence()                         do { asm volatile ("mfence" ::: "memory"); } while (0)
#define lfence()                         do { asm volatile ("lfence" ::: "memory"); } while (0)
#define sfence()                         do { asm volatile ("sfence" ::: "memory"); } while (0)

static inline void __attribute__((noreturn)) _halt()
{
    // memory we are sure won't be written to
    uint8_t dont[CPU_INFO.monitor_mwait ? 2 * CPU_INFO.largest_monitor_line_size : 8];
    while (true)
    {
        disable_interrupts();
        if (CPU_INFO.monitor_mwait)
        {
            // aligned address that fits the whole line size
            uintptr_t unaligned_address = (uintptr_t)dont + CPU_INFO.largest_monitor_line_size;
            void* monitor_address = (void*)(unaligned_address - (unaligned_address % CPU_INFO.largest_monitor_line_size));
            monitor(monitor_address, 0, 0);
            mwait((((CPU_INFO.deepest_ps_c_state - 1) & 0b1111) << 4) | ((CPU_INFO.mwait_c_sub_states[CPU_INFO.deepest_ps_c_state] - 1) & 0b1111), 0);
        }
        else
            hlt();
    }
    __builtin_unreachable();
}

static inline void __attribute__((noreturn)) cause_halt(const char* func, const char* file, int line)
{
    disable_interrupts();
    // LOG(ERROR, "Kernel halted in function \"%s\" at line %d in file \"%s\"", func, line, file);
    (void)func; (void)file; (void)line;
    _halt();
}

static inline void simple_cause_halt(void)
{
    disable_interrupts();
    // LOG(ERROR, "Kernel halted");
    _halt();
}

#define halt() do {fflush(stdout); cause_halt(__CURRENT_FUNC__, __FILE__, __LINE__); __builtin_unreachable();} while (0)

#define physical_null ((physical_address_t)0)
