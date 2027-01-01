#pragma once

#include <multitasking/preempt.h>
#include <stdbool.h>
#include <cpu/registers.h>
#include <cpu/util.h>
#include <util/error.h>
#include <util/assert.h>

typedef struct
{
    int flag;
} spinlock_noint_t;
typedef struct
{
    int flag;
} spinlock_t;

#define SPINLOCK_INIT           ((spinlock_t){ 0 })
#define SPINLOCK_NOINT_INIT     ((spinlock_noint_t){ 0 })

static inline __attribute__((always_inline)) void acquire_spinlock(spinlock_t* spinlock)
{
    ASSUME(spinlock);
    // Heavily "inspired" (basically the same code really) by Brendan's code
    
    // Try to atomically acquire the lock immediately in case it is cleared
    if (!__atomic_exchange_n(&spinlock->flag, 1, __ATOMIC_ACQUIRE)) goto end;

    while (true)
    {
        __builtin_ia32_pause();
        // Since we might be spinning for a while,
        // Checking the lock status not atomically doesn't really impact lock performance,
        // but reduces bus contention
        if (spinlock->flag == 0)
        {
            if (!__atomic_exchange_n(&spinlock->flag, 1, __ATOMIC_ACQUIRE))
                goto end;
        }
    }

end:
    disable_preemption();
}

static inline __attribute__((always_inline)) void release_spinlock(spinlock_t* spinlock)
{
    __atomic_exchange_n(&spinlock->flag, 0, __ATOMIC_RELEASE);
    enable_preemption();
}

static inline uint32_t acquire_spinlock_noint(spinlock_noint_t* spinlock)
{
    ASSUME(spinlock);

    // Only an atomic increment
    // Do this at the top to not delay interrupts more
    disable_preemption();

    uint32_t eflags = get_rflags();
    disable_interrupts();
    // Heavily "inspired" (basically the same code really) by Brendan's code
    
    // Try to atomically acquire the lock immediately in case it is cleared
    if (!__atomic_exchange_n(&spinlock->flag, 1, __ATOMIC_ACQUIRE)) goto end;

    while (true)
    {
        enable_interrupts();
        __builtin_ia32_pause();
        // Since we might be spinning for a while,
        // Checking the lock status not atomically doesn't really impact lock performance,
        // but reduces bus contention
        if (spinlock->flag == 0)
        {
            disable_interrupts();
            if (!__atomic_exchange_n(&spinlock->flag, 1, __ATOMIC_ACQUIRE))
                goto end;
        }
    }

end:
    return eflags;
}

static inline void release_spinlock_noint(spinlock_noint_t* spinlock, uint32_t eflags)
{
    __atomic_exchange_n(&spinlock->flag, 0, __ATOMIC_RELEASE);
	set_rflags_if(eflags);
	enable_preemption();
}
