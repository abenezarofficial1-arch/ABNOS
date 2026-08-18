/*
 * ABN OS - system timer.
 *
 * v0 drives the timer from the legacy PIT on IRQ 0. It provides a monotonic
 * tick counter and a busy-wait sleep; there is no scheduler in v0.
 */
#ifndef KERNEL_TIMER_H
#define KERNEL_TIMER_H

#include <abn/status.h>
#include <abn/types.h>

abn_status_t abn_timer_initialize(uint32_t frequency_hz);
bool abn_timer_is_ready(void);

uint64_t abn_timer_ticks(void);
uint32_t abn_timer_frequency(void);
uint64_t abn_timer_uptime_ms(void);

/* Busy-waits until the tick counter has advanced far enough. Requires
 * interrupts to be enabled. */
void abn_timer_sleep_ms(uint64_t milliseconds);

#endif /* KERNEL_TIMER_H */
