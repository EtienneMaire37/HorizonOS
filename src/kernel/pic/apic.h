#pragma once

#include <stdint.h>
#include <stdbool.h>

#include <cpu/msr.h>
#include <pic/defs.h>

// * xAPIC MMIO base
extern volatile local_apic_registers_t* lapic;

#define LAPIC_TIMER_DIVIDE_BY_1     0b1011
#define LAPIC_TIMER_DIVIDE_BY_2     0b0000
#define LAPIC_TIMER_DIVIDE_BY_4     0b0001
#define LAPIC_TIMER_DIVIDE_BY_8     0b0010
#define LAPIC_TIMER_DIVIDE_BY_16    0b0011
#define LAPIC_TIMER_DIVIDE_BY_32    0b1000
#define LAPIC_TIMER_DIVIDE_BY_64    0b1001
#define LAPIC_TIMER_DIVIDE_BY_128   0b1010

#define LAPIC_TIMER_ONE_SHOT        0x00000
#define LAPIC_TIMER_PERIODIC        0x20000
#define LAPIC_TIMER_TSC_DEADLINE    0x40000

#define LAPIC_TIMER_UNMASKED        0x00000
#define LAPIC_TIMER_MASKED          0x10000

void apic_map_irq_from_source(int irq_number, int isr_number);
void apic_mask_irq_from_source(int irq_number);

void lapic_init(void);
uint32_t lapic_get_cpu_id(void);
void lapic_send_eoi(void);
void lapic_set_spurious_interrupt_number(uint8_t int_num);
void lapic_enable(void);
void lapic_write_tpr(uint8_t p);
uint32_t lapic_read_ppr(void);
void lapic_write_timer_lvt(uint32_t lvt);
void lapic_write_divide_configuration(uint32_t conf);
void lapic_write_initial_count(uint32_t count);
uint32_t lapic_read_current_count(void);

static inline bool is_bsp(void)
{
    // * BSP bit
    return (rdmsr(IA32_APIC_BASE_MSR) & (1 << 8)) != 0;
}
