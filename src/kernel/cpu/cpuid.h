#pragma once

#include <cpu/cpu_info.h>
#include <cpu/segbase.h>
#include <stdbool.h>
#include <util/assert.h>
#include <fpu/fpu.h>

#define cpuid_no_check(eax, return_eax, return_ebx, return_ecx, return_edx)  asm volatile("cpuid" : "=a" (return_eax), "=b" (return_ebx), "=c" (return_ecx), "=d" (return_edx) : "a" (eax));
#define cpuid(eax, return_eax, return_ebx, return_ecx, return_edx)  do { ASSUME(CPU_INFO.cpuid_highest_function_parameter >= eax || ((eax & 0x80000000) && CPU_INFO.cpuid_highest_extended_function_parameter >= eax)); \
                                                                    asm volatile("cpuid" : "=a" (return_eax), "=b" (return_ebx), "=c" (return_ecx), "=d" (return_edx) : "a" (eax)); } while (0)
#define cpuid_with_ecx(eax, ecx, return_eax, return_ebx, return_ecx, return_edx)    do { ASSUME(CPU_INFO.cpuid_highest_function_parameter >= eax || ((eax & 0x80000000) && CPU_INFO.cpuid_highest_extended_function_parameter >= eax)); \
                                                                                    asm volatile("cpuid" : "=a" (return_eax), "=b" (return_ebx), "=c" (return_ecx), "=d" (return_edx) : "a" (eax), "c"(ecx)); } while (0)
