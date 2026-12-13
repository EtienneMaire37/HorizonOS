#include "multitasking/thread.h"
#include <initrd/initrd.h>
#include <stddef.h>

initrd_file_t* kernel_symbols_file = NULL;

#include <sys/wait.h>
#include <multitasking/syscall.h>
#include <int/int.h>
#include <int/irq.h>
#include <pic/pic.h>
#include <gdt/gdt.h>
#include <multitasking/multitasking.h>
#include <panic/panic.h>

#define return_from_isr() return; // { if (multitasking_enabled) { if (registers->cs != KERNEL_CODE_SEGMENT) task_handle_signal_to_userspace(registers); } task_exit_critical_section(current_thread); return; }

void interrupt_handler(interrupt_registers_t* registers)
{
    if (registers->interrupt_number == NON_MASKABLE_INTERRUPT)
        return_from_isr();
    
    // task_enter_critical_section(current_thread);

    if (registers->interrupt_number < 32)       // * Fault
    {
        #define EXCEPTION_LOG_DATA      "Fault : Exception number : %" PRIu64 " ; Error : %s ; Error code = %#" PRIx64 " ; cr2 = %#" PRIx64 " ; cr3 = %#" PRIx64 " ; rip = %#" PRIx64, \
            registers->interrupt_number, get_error_message(registers->interrupt_number, registers->error_code), \
            registers->error_code, registers->cr2, registers->cr3, registers->rip

        if (current_thread.ptr)
            LOG(WARNING, "[task \"%s\" (pid %u)]: ", current_thread.ptr->name, current_thread.ptr->pid);

        if (current_thread.ptr)
            CONTINUE_LOG(WARNING, EXCEPTION_LOG_DATA);
        else
            LOG(WARNING, EXCEPTION_LOG_DATA);

        LOG(WARNING, "CS: %#016" PRIx64 " DS: %#016" PRIx64 " SS: %#016" PRIx64, registers->cs, registers->ds, registers->ss);
        log_segbase();

        if (current_thread.ptr)
        {
            if (current_thread.ptr->ring == RING_0 || registers->interrupt_number == DOUBLE_FAULT || registers->interrupt_number == MACHINE_CHECK)
                kernel_panic(registers);
            else
            {
                // print_stack_trace(registers->rip, registers->rbp, false);
                // int signum = get_signal_from_exception(registers);
                // uint32_t flags = lock_scheduler();
                // __task_send_signal(current_thread, signum);
                // __kill_task(current_thread, signum);
                // unlock_scheduler(flags);
                kernel_panic(registers);
            }
        }
        else
            kernel_panic(registers);
        return_from_isr();
    }

    if (registers->interrupt_number < 32 + 16)  // * PIC IRQs
    {
        uint8_t irq_number = registers->interrupt_number - 32;

        if (irq_number == 7 && !(pic_get_isr() >> 7))
            return_from_isr();
        if (irq_number == 15 && !(pic_get_isr() >> 15))
        {
            outb(PIC1_CMD, PIC_EOI);
            return_from_isr();
        }

        pic_send_eoi(irq_number);

        return_from_isr();
    }

    // * APIC interrupt (probably)

    handle_apic_irq(registers);

    return_from_isr();
}
