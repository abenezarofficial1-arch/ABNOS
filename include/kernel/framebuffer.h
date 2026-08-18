/*
 * ABN OS - generic framebuffer interface.
 *
 * The rest of the kernel draws through this interface and never touches the
 * bootloader framebuffer structure or a pixel format directly, so that a
 * future ABN GUI can sit on top of any display backend.
 */
#ifndef KERNEL_FRAMEBUFFER_H
#define KERNEL_FRAMEBUFFER_H

#include <abn/status.h>
#include <abn/types.h>

struct limine_framebuffer;

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t pitch_bytes;
    uint32_t bits_per_pixel;
} abn_framebuffer_info_t;

abn_status_t abn_framebuffer_initialize(const struct limine_framebuffer *fb);
bool abn_framebuffer_is_ready(void);
const abn_framebuffer_info_t *abn_framebuffer_info(void);

/* Colours are passed as 0x00RRGGBB and converted to the hardware format. */
void abn_framebuffer_put_pixel(uint32_t x, uint32_t y, uint32_t rgb);
void abn_framebuffer_fill(uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t rgb);
void abn_framebuffer_clear(uint32_t rgb);
/* Scrolls the whole framebuffer up by the given number of pixel rows. */
void abn_framebuffer_scroll_up(uint32_t pixel_rows, uint32_t fill_rgb);

#endif /* KERNEL_FRAMEBUFFER_H */
