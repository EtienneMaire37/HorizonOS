#include <multicore/spinlock.h>
#include <io/io.h>
#include <pit/pit.h>

static spinlock_noint_t pit_lock = SPINLOCK_NOINT_INIT;

uint16_t pit_channel0_read_count(void)
{
	uint16_t count = 0;
	
	uint32_t flags = acquire_spinlock_noint(&pit_lock);

	outb(PIT_COMMAND, PIT_CHANNEL_0 | PIT_LATCH_COUNT_VALUE);
	
	count = inb(PIT_CHANNEL_0_DATA);
	count |= inb(PIT_CHANNEL_0_DATA) << 8;

	release_spinlock_noint(&pit_lock, flags);
	
	return count;
}
void pit_channel0_write_reload_count(uint16_t count)
{
	uint32_t flags = acquire_spinlock_noint(&pit_lock);

	outb(PIT_COMMAND, PIT_CHANNEL_0 | PIT_INTERRUPT_ON_COUNT | PIT_LOBYTE_HIBYTE | PIT_BINARY);
	
    outb(PIT_CHANNEL_0_DATA, count & 0xff);
    outb(PIT_CHANNEL_0_DATA, count >> 8);

	release_spinlock_noint(&pit_lock, flags);
}
