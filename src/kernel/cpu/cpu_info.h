#pragma once

#include <fpu/fpu.h>

typedef enum
{
    CPU_UNKNOWN,
    CPU_INTEL,
    CPU_AMD
} cpu_brand_t;

typedef struct __attribute__((packed))
{
    // fpu
    xsave_instruction_t xsave_instruction;
    uint8_t* fpu_default_state;
    uint64_t fpu_state_component_bitmap;
    uint32_t xsave_area_size, xsave_area_pages;
    bool xsave_supported, fxsave_supported;
    // cpuid
    uint32_t cpuid_highest_function_parameter, cpuid_highest_extended_function_parameter;
    uint16_t smallest_monitor_line_size;
    uint16_t largest_monitor_line_size;
    cpu_brand_t cpu_brand;
    char manufacturer_id_string[13];
    bool tpause_supported;
    bool monitor_mwait;
    uint8_t deepest_ps_c_state;
    uint8_t mwait_c_sub_states[8];
    // temperature
    uint8_t tcc_activation_temperature;
    bool temperature_sensor;
    // tsc
    uint64_t tsc_cycles_per_second;
    bool tsc_is_invariant;
    // lapic timer
    uint64_t lapic_timer_one_shot_frequency;
    bool lapic_timer_tsc_deadline_mode_support;
    // paging
    uint8_t physical_address_width; // M
    bool pat_enabled;
    // fsgsbase
    bool fsgsbase;
    // hal
    bool hal_timers_initialized;
    // multitasking
    bool preempt_queued;
    int preempt_disable_depth;
} cpuid_info_t;

// _Static_assert(sizeof(cpuid_info_t) == 0, "");

#define CPU_INFO_INIT ((cpuid_info_t){ .xsave_instruction = NO_FPU, .fpu_default_state = NULL, .fpu_state_component_bitmap = 0, .xsave_supported = false, .fxsave_supported = false, \
                      .cpuid_highest_function_parameter = 0, .cpuid_highest_extended_function_parameter = 0, .manufacturer_id_string = { 0 }, .cpu_brand = CPU_UNKNOWN, \
                      .temperature_sensor = false, .tsc_cycles_per_second = 0, .tsc_is_invariant = false, .fsgsbase = false, \
                      .physical_address_width = 36, .pat_enabled = false, \
                      .lapic_timer_one_shot_frequency = 0, .lapic_timer_tsc_deadline_mode_support = false, \
                      .tpause_supported = false, .monitor_mwait = false, \
                      .smallest_monitor_line_size = 0, .largest_monitor_line_size = 0, \
                      .mwait_c_sub_states[0] = 0, .mwait_c_sub_states[1] = 0, .mwait_c_sub_states[2] = 0, .mwait_c_sub_states[3] = 0, .mwait_c_sub_states[4] = 0, .mwait_c_sub_states[5] = 0, .mwait_c_sub_states[6] = 0, .mwait_c_sub_states[7] = 0, \
                      .deepest_ps_c_state = 0, \
                      .hal_timers_initialized = false, \
                      .preempt_queued = false, .preempt_disable_depth = 0 })

#define CPU_INFO (get_cpu_struct()->cpu_info)

typedef struct per_cpu_data per_cpu_data_t;
extern per_cpu_data_t* get_cpu_struct(void);
