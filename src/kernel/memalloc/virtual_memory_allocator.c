#include <paging/paging.h>
#include <memalloc/virtual_memory_allocator.h>
#include <cpu/memory.h>
#include <memalloc/page_frame_allocator.h>

const uint64_t start = MAX_MEMORY; // 0x800000;
bool vmm_initialized = false;

spinlock_noint_t vmm_lock = SPINLOCK_NOINT_INIT;

static void* __vmm_find_free_pages(void* hint, size_t pages, memory_half_t half)
{
    static void* global_hint = NULL;
    void* current_hint = hint ? hint : global_hint;
    ASSUME(vmm_initialized);
    for (uint64_t vaddr = ((uint64_t)current_hint + 0xfff) & ~0xfff;; vaddr += 0x1000)
    {
        // Assumes CANONICAL_ADDRESS_HOLE_END=-CANONICAL_ADDRESS_HOLE_START
        if (half == LOWER_HALF) vaddr &= ~CANONICAL_ADDRESS_HOLE_END;
        else                    vaddr |=  CANONICAL_ADDRESS_HOLE_END;
        if ((vaddr & ~CANONICAL_ADDRESS_HOLE_END) + 0x1000ULL * pages >= CANONICAL_ADDRESS_HOLE_START)
            vaddr = start + half * CANONICAL_ADDRESS_HOLE_END;
        if (vaddr <= start + half * CANONICAL_ADDRESS_HOLE_END)
            vaddr = start + half * CANONICAL_ADDRESS_HOLE_END;

        bool found_space = true;
        for (uint64_t offset = 0; offset < 0x1000ULL * pages; offset += 0x1000)
        {
            if (!__is_page_free(vaddr + offset))
            {
                vaddr += offset;
                found_space = false;
                break;
            }
        }

        if (!found_space) continue;

        global_hint = (void*)((uint64_t)vaddr + 0x1000 * pages);

        return (void*)vaddr;
    }
    __builtin_unreachable();
}

void* vmm_find_free_user_space_pages(void* hint, size_t pages)
{
    uint32_t flags = acquire_spinlock_noint(&vmm_lock);
    void* ret = __vmm_find_free_pages(hint, pages, LOWER_HALF);
    release_spinlock_noint(&vmm_lock, flags);
    return ret;
}

void* __vmm_find_free_kernel_space_pages(void* hint, size_t pages)
{
    return __vmm_find_free_pages(hint, pages, HIGHER_HALF);
}
