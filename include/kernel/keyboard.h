/*
 * ABN OS - PS/2 keyboard driver.
 *
 * Translates scan code set 1 into abstract input events and pushes them into
 * the input subsystem. Nothing outside this driver reads the PS/2 ports.
 */
#ifndef KERNEL_KEYBOARD_H
#define KERNEL_KEYBOARD_H

#include <abn/status.h>
#include <abn/types.h>

abn_status_t abn_keyboard_initialize(void);
bool abn_keyboard_is_ready(void);

#endif /* KERNEL_KEYBOARD_H */
