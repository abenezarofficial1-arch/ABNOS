/*
 * ABN OS - Programmable Interval Timer (Intel 8253/8254) driver.
 *
 * Channel 0 is wired to IRQ 0 and runs in mode 3 (square wave). The input
 * frequency of the PIT is fixed at 1.193182 MHz on PC-compatible hardware.
 */
#include <abn/config.h>
#include <arch/x86_64/io.h>
#include <kernel/interrupts.h>
#include <kernel/log.h>
#include <kernel/timer.h>

#define PIT_CHANNEL0_DATA 0x40
#define PIT_COMMAND       0x43

#define PIT_BASE_FREQUENCY 1193182u

/* Channel 0, access mode lobyte/hibyte, mode 3, binary counting. */
#define PIT_MODE3_SQUARE_WAVE 0x36

#define PIT_IRQ_LINE 0

static volatile uint64_t g_ticks;
static uint32_t g_frequency;
static bool g_ready;

static void timer_irq_handler(abn_interrupt_frame_t *frame)
{
    (void)frame;
    g_ticks++;
}

abn_status_t abn_timer_initialize(uint32_t frequency_hz)
{
    if (frequency_hz == 0 || frequency_hz > PIT_BASE_FREQUENCY) {
        return ABN_INVALID_ARGUMENT;
    }

    uint32_t divisor = PIT_BASE_FREQUENCY / frequency_hz;
    if (divisor == 0 || divisor > 0xFFFF) {
        return ABN_INVALID_ARGUMENT;
    }

    g_ticks = 0;
    g_frequency = PIT_BASE_FREQUENCY / divisor; /* the rate actually achieved */

    abn_status_t status = abn_irq_register(PIT_IRQ_LINE, timer_irq_handler);
    if (status != ABN_OK) {
        return status;
    }

    abn_outb(PIT_COMMAND, PIT_MODE3_SQUARE_WAVE);
    abn_outb(PIT_CHANNEL0_DATA, (uint8_t)(divisor & 0xFF));
    abn_outb(PIT_CHANNEL0_DATA, (uint8_t)((divisor >> 8) & 0xFF));

    g_ready = true;
    return ABN_OK;
}

bool abn_timer_is_ready(void) { return g_ready; }
uint64_t abn_timer_ticks(void) { return g_ticks; }
uint32_t abn_timer_frequency(void) { return g_frequency; }

uint64_t abn_timer_uptime_ms(void)
{
    if (!g_ready || g_frequency == 0) {
        return 0;
    }
    return (g_ticks * 1000ULL) / g_frequency;
}

void abn_timer_sleep_ms(uint64_t milliseconds)
{
    if (!g_ready || g_frequency == 0) {
        return;
    }

    uint64_t target_ticks = g_ticks + ((milliseconds * g_frequency) / 1000ULL);
    while (g_ticks < target_ticks) {
        __asm__ volatile("hlt");
    }
}
