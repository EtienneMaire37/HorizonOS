#pragma once

#include <cpu/util.h>
#include <paging/paging.h>

physical_address_t create_empty_vas(int supervisor);
void free_vas(physical_address_t pml4_address);
