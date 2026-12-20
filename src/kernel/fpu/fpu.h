#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    XSAVES,
    XSAVEOPT,
    XSAVEC,
    XSAVE,
    FXSAVE,
    FSAVE,
    NO_FPU
} xsave_instruction_t;

const char* fpu_get_save_instruction_name(xsave_instruction_t inst);
uint64_t get_supported_xcr0(void);
uint32_t get_xsave_area_size(void);
uint64_t get_xcr0(void);
void load_xcr0(uint64_t xcr0);
void enable_fpu(void);

void fpu_init_defaults(void);
void fpu_init(void);
void fpu_save_state(uint8_t* fpu_state);
void fpu_save_state_explicit(uint8_t* s, xsave_instruction_t instruction, uint64_t state_component_bitmap);
void fpu_restore_state_explicit(uint8_t* s, xsave_instruction_t instruction, uint64_t state_component_bitmap);
void fpu_restore_state(uint8_t* fpu_state);
void fpu_state_init(uint8_t* fpu_state);
uint8_t* fpu_state_create();
void fpu_state_destroy(uint8_t** data);
uint8_t* fpu_state_create_copy(uint8_t* state);
