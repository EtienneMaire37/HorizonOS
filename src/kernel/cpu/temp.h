#pragma once

#include <cpu/segbase.h>
#include <stdint.h>
#include <stdbool.h>
#include <cpu/cpuid.h>
#include <cpu/msr.h>

static inline void cpu_init_sensor(void)
{
    // * The processor supports a digital thermal sensor if CPUID.06H.EAX[0] = 1.
    // * -- Intel manual vol 3B 15.8.5.1
    if (CPU_INFO.cpuid_highest_function_parameter >= 0x6)
    {
        uint32_t eax = 0, ebx, ecx, edx;
        cpuid(0x6, eax, ebx, ecx, edx);
        CPU_INFO.temperature_sensor = eax & 1;
    }
    else
        CPU_INFO.temperature_sensor = false;
}

static inline void cpu_read_tcc(void)
{
    if (!CPU_INFO.temperature_sensor) return;
    uint64_t val = rdmsr(MSR_TEMPERATURE_TARGET_MSR);
    CPU_INFO.tcc_activation_temperature = (val >> 16) & 0xff;
}

static inline uint8_t cpu_read_temp(void)
{
    if (!CPU_INFO.temperature_sensor) return 0;
    uint64_t val = rdmsr(IA32_THERM_STATUS_MSR);
    if (((val >> 31) & 1) == 0)
        return 0;
    uint8_t readout = (val >> 16) & 0x7f;
    if (readout > CPU_INFO.tcc_activation_temperature)
        return 0;
    // uint8_t resolution = (val >> 27) & 0x0f;
    return CPU_INFO.tcc_activation_temperature - readout;
}
