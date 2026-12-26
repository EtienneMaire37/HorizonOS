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

static inline void __attribute__((noreturn)) _halt()
{
    while (true)
    {
        disable_interrupts();
        // TODO: monitor/mwait
        if (CPU_INFO.monitor_mwait)
        {
            uint8_t dont[CPU_INFO.largest_monitor_line_size];
            monitor(&dont, 0, 0);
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

// * Only support 48-bit canonical addresses for now (4 level paging)
static inline bool __attribute__((const)) is_address_canonical(uint64_t address)
{
    return (address < 0x0000800000000000ULL) || (address >= 0xffff800000000000ULL);
}
static inline uint64_t __attribute__((const)) make_address_canonical(uint64_t address)
{
    if (address & 0x0000800000000000ULL)
        return address | 0xffff800000000000ULL;
    else
        return address & 0x00007fffffffffffULL;
}

#define physical_null ((physical_address_t)0)
