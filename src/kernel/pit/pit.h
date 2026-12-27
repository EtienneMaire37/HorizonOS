#pragma once

#include <stdint.h>

#define PIT_CHANNEL_0_DATA         0x40
#define PIT_CHANNEL_1_DATA         0x41
#define PIT_CHANNEL_2_DATA         0x42
#define PIT_COMMAND                0x43

#define PIT_CHANNEL_0              0x00
#define PIT_CHANNEL_1              0x40
#define PIT_CHANNEL_2              0x80
// v 8254 only
#define PIT_READ_BACK              0xC0

#define PIT_LATCH_COUNT_VALUE      0x00
#define PIT_LOBYTE                 0x10
#define PIT_HIBYTE                 0x20
#define PIT_LOBYTE_HIBYTE          0x30

#define PIT_INTERRUPT_ON_COUNT     0x00
#define PIT_HARDWARE_ONE_SHOT      0x02
#define PIT_RATE_GENERATOR         0x04
#define PIT_SQUARE_WAVE_GENERATOR  0x06
#define PIT_SOFTWARE_STROBE        0x08
#define PIT_HARDWARE_STROBE        0x0A

#define PIT_BINARY                 0x00
#define PIT_BCD                    0x01

#define PIT_FREQUECY_NUM           3579545
#define PIT_FREQUECY_DENOM         3

uint16_t pit_channel0_read_count(void);
void pit_channel0_write_reload_count(uint16_t count);
