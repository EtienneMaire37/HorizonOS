#pragma once

#include <stdint.h>

static inline uint32_t __attribute__((const)) pcg_hash(uint32_t input)
{
    uint32_t state = input * 747796405 + 2891336453;
    uint32_t word = ((state >> ((state >> 28) + 4)) ^ state) * 277803737;
    return (word >> 22) ^ word;
}
static inline uint32_t __attribute__((const)) hash32(uint32_t value)
{
	return pcg_hash(value);
}
static inline uint32_t __attribute__((const)) hash64(uint64_t value)
{
	return hash32(value & 0xffffffff) + hash32((value & 0xffffffff) ^ (value >> 32));
}

