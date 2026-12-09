#include <multitasking/syscall.h>
#include <debug/out.h>

uint64_t c_syscall_handler(interrupt_registers_t* registers, void** return_address)
{
    (void)return_address;
    LOG(TRACE, "SYSCALL %#" PRIx64, registers->rax);
    sc_ret_errno = ENOSYS;
    return registers->rsp;
}
