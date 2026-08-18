/*
 * ABN OS - serial debug port driver (16550 UART on COM1).
 *
 * Serial is the kernel's most reliable output channel: it works even when
 * the framebuffer is broken, and QEMU/VirtualBox can capture it to a file.
 */
#ifndef KERNEL_SERIAL_H
#define KERNEL_SERIAL_H

#include <abn/status.h>
#include <abn/types.h>

abn_status_t abn_serial_initialize(void);
bool abn_serial_is_ready(void);

void abn_serial_putchar(char c);
void abn_serial_write(const char *text, size_t length);
void abn_serial_write_string(const char *text);
void abn_serial_write_dec(uint64_t value);
void abn_serial_write_hex(uint64_t value);

#endif /* KERNEL_SERIAL_H */
