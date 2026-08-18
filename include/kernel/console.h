/*
 * ABN OS - text console built on top of the framebuffer driver.
 *
 * The console owns cursor position, scrolling and colour; it knows nothing
 * about pixel formats, which is the framebuffer driver's job.
 */
#ifndef KERNEL_CONSOLE_H
#define KERNEL_CONSOLE_H

#include <abn/status.h>
#include <abn/types.h>

abn_status_t abn_console_initialize(void);
bool abn_console_is_ready(void);

void abn_console_clear(void);
void abn_console_write(const char *text, size_t length);
void abn_console_putchar(char c);
void abn_console_set_color(uint32_t foreground_rgb);
uint32_t abn_console_get_color(void);

uint32_t abn_console_columns(void);
uint32_t abn_console_rows(void);

#endif /* KERNEL_CONSOLE_H */
