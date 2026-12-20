#include <cpu/cpu_info.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <fpu/fpu.h>
#include <util/error.h>

#include <memalloc/page_frame_allocator.h>
#include <debug/out.h>
#include <assert.h>

#include <util/defs.h>
#include <cpu/registers.h>
#include <cpu/cpuid.h>
#include <debug/out.h>

const char* fpu_get_save_instruction_name(xsave_instruction_t inst)
{
    switch (inst)
    {
    def_case(XSAVES)
    def_case(XSAVEOPT)
    def_case(XSAVEC)
    def_case(XSAVE)
    def_case(FXSAVE)
    def_case(FSAVE)
    default:
        return "NO_FPU";
    }
}

uint64_t get_supported_xcr0(void)
{
    uint32_t eax = 0, ebx, ecx, edx = 0;
// * 64-bit bitmap of state-components
// * supported by XCR0 on this CPU.
    cpuid_with_ecx(0x0d, 0, eax, ebx, ecx, edx);
    return ((uint64_t)edx << 32) | eax;
}
uint32_t get_xsave_area_size(void)
{
    uint32_t eax, ebx = 0, ecx, edx;
// * Maximum size (in bytes)
// * of XSAVE save area for the set
// * of state-components currently set in XCR0.
    cpuid_with_ecx(0x0d, 0, eax, ebx, ecx, edx);
    return ebx;
}

uint64_t get_xcr0(void)
{
    uint64_t eax, edx;
    asm volatile("xgetbv" : "=a"(eax), "=d"(edx) : "c"(0));
    return (edx << 32) | (eax & 0xffffffff);
}

void load_xcr0(uint64_t xcr0)
{
    asm volatile("xsetbv" :: "a"(xcr0 & 0xffffffff), "c"(0), "d"(xcr0 >> 32));
}

void enable_fpu(void)
{
    uint64_t cr4 = get_cr4();
    if (CPU_INFO.fxsave_supported)
        cr4 |= (1 << 9);    // * OSFXSR
    if (CPU_INFO.xsave_supported)
        cr4 |= (1 << 18);   // * OSXSAVE
    load_cr4(cr4);
    uint64_t cr0 = get_cr0();
    cr0 &= ~(1 << 2);   // * clear EM
    cr0 |= (1 << 1);    // * set   MP
    load_cr0(cr0);

    if (CPU_INFO.xsave_supported)
    {
        CPU_INFO.fpu_state_component_bitmap = get_supported_xcr0();
        LOG(DEBUG, "XCR0: %#" PRIx64, CPU_INFO.fpu_state_component_bitmap);
        load_xcr0(CPU_INFO.fpu_state_component_bitmap);
    }
}

void fpu_init_defaults(void)
{
    CPU_INFO.xsave_area_size = CPU_INFO.xsave_supported ? get_xsave_area_size() : 512;
    CPU_INFO.xsave_area_pages = (CPU_INFO.xsave_area_size + 0xfff) / 0x1000;

    LOG(DEBUG, "%s area is %u bytes long (%u page%s)", fpu_get_save_instruction_name(CPU_INFO.xsave_instruction), CPU_INFO.xsave_area_size, CPU_INFO.xsave_area_pages, CPU_INFO.xsave_area_pages == 1 ? "" : "s");
    printf("%s area is %u bytes long (%u page%s)\n", fpu_get_save_instruction_name(CPU_INFO.xsave_instruction), CPU_INFO.xsave_area_size, CPU_INFO.xsave_area_pages, CPU_INFO.xsave_area_pages == 1 ? "" : "s");

    CPU_INFO.fpu_default_state = pfa_allocate_contiguous_pages(CPU_INFO.xsave_area_pages);
// !!! The XSAVE instruction does not write any part of the XSAVE header other than the XSTATE_BV field; in particular,
// !!! it does *not* write to the XCOMP_BV field.
    memset((uint8_t*)CPU_INFO.fpu_default_state, 0, CPU_INFO.xsave_area_size);
    fpu_init();
    fpu_save_state(CPU_INFO.fpu_default_state);

}

void fpu_init(void)
{
    asm volatile("fninit" ::: "memory");
}

void fpu_save_state(uint8_t* s)
{
    fpu_save_state_explicit(s, CPU_INFO.xsave_instruction, CPU_INFO.fpu_state_component_bitmap);
}
void fpu_save_state_explicit(uint8_t* s, xsave_instruction_t instruction, uint64_t state_component_bitmap)
{
    switch (instruction)
    {
    // case XSAVES:
    //     asm volatile("xsaves [rdi]" :: "a"(fpu_state_component_bitmap & 0xffffffff), "D"(s), "d"(fpu_state_component_bitmap >> 32) : "memory");
    //     break;
    case XSAVEOPT:
        asm volatile("xsaveopt [rdi]" :: "a"(state_component_bitmap & 0xffffffff), "D"(s), "d"(state_component_bitmap >> 32) : "memory");
        break;
    case XSAVEC:
        asm volatile("xsavec [rdi]" :: "a"(state_component_bitmap & 0xffffffff), "D"(s), "d"(state_component_bitmap >> 32) : "memory");
        break;
    case XSAVE:
        asm volatile("xsave [rdi]" :: "a"(state_component_bitmap & 0xffffffff), "D"(s), "d"(state_component_bitmap >> 32) : "memory");
        break;
    case FXSAVE:
        asm volatile("fxsave [rdi]" :: "D"(s) : "memory");
        break;
    case FSAVE:
        asm volatile("fsave [rdi]" :: "D"(s) : "memory");
        break;
    default:
        FATAL("Unknown XSAVE instruction");
    }
}

void fpu_restore_state(uint8_t* s)
{
    fpu_restore_state_explicit(s, CPU_INFO.xsave_instruction, CPU_INFO.fpu_state_component_bitmap);
}

void fpu_restore_state_explicit(uint8_t* s, xsave_instruction_t instruction, uint64_t state_component_bitmap)
{
    switch (instruction)
    {
    // case XSAVES:
    //     asm volatile("xrstors [rdi]" :: "a"(fpu_state_component_bitmap & 0xffffffff), "D"(s), "d"(fpu_state_component_bitmap >> 32) : "memory");
    //     break;
    case XSAVEOPT:
        asm volatile("xrstor [rdi]" :: "a"(state_component_bitmap & 0xffffffff), "D"(s), "d"(state_component_bitmap >> 32) : "memory");
        break;
    case XSAVEC:
        asm volatile("xrstor [rdi]" :: "a"(state_component_bitmap & 0xffffffff), "D"(s), "d"(state_component_bitmap >> 32) : "memory");
        break;
    case XSAVE:
        asm volatile("xrstor [rdi]" :: "a"(state_component_bitmap & 0xffffffff), "D"(s), "d"(state_component_bitmap >> 32) : "memory");
        break;
    case FXSAVE:
        asm volatile("fxrstor [rdi]" :: "D"(s) : "memory");
        break;
    case FSAVE:
        asm volatile("frstor [rdi]" :: "D"(s) : "memory");
        break;
    default:
        FATAL("Unknown XRSTOR instruction");
    }
}

void fpu_state_init(uint8_t* s)
{
    ASSUME(s);
    memcpy((uint8_t*)s, (uint8_t*)CPU_INFO.fpu_default_state, CPU_INFO.xsave_area_size);
}

uint8_t* fpu_state_create_empty()
{
    // * Alignment is needed
    uint8_t* ptr = pfa_allocate_contiguous_pages(CPU_INFO.xsave_area_pages);

    ASSUME(ptr);
    ASSUME(((uintptr_t)ptr & 0xfff) == 0);

    memset(ptr, 0, CPU_INFO.xsave_area_size);
    // LOG(DEBUG, "Allocated FPU state: %p", ptr);
    return ptr;
}

uint8_t* fpu_state_create()
{
    uint8_t* data = fpu_state_create_empty();
    fpu_state_init(data);
    return data;
}

uint8_t* fpu_state_create_copy(uint8_t* state)
{
    ASSUME(state);
    uint8_t* data = fpu_state_create_empty();
    memcpy((uint8_t*)data, (uint8_t*)state, CPU_INFO.xsave_area_size);
    return data;
}

void fpu_state_destroy(uint8_t** data)
{
    if (!data) return;
    if (!(*data)) return;

    // LOG(DEBUG, "Freeing FPU state: %p", *data);

    pfa_free_contiguous_pages((void*)*data, CPU_INFO.xsave_area_pages);
    (*data) = NULL;
}
