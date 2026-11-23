#pragma once

#include "../random/pcg.h"

static inline uint32_t hash64(uint64_t value)
{
	return pcg_hash(value & 0xffffffff) + pcg_hash((value & 0xffffffff) ^ (value >> 32));
}

