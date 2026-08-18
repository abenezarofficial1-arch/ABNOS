/*
 * ABN OS - linear framebuffer driver.
 *
 * The bootloader hands us a linear framebuffer with an explicit channel
 * layout (mask size + shift per channel). All colours in the kernel are
 * 0x00RRGGBB and are converted here, so no other file needs to know the
 * hardware pixel format.
 */
#include <kernel/framebuffer.h>
#include <kernel/string.h>
#include <limine.h>

static volatile uint8_t *g_pixels;
static abn_framebuffer_info_t g_info;
static bool g_ready;

/* Channel layout as reported by the bootloader. */
static uint8_t g_red_shift, g_red_size;
static uint8_t g_green_shift, g_green_size;
static uint8_t g_blue_shift, g_blue_size;
static uint8_t g_bytes_per_pixel;

abn_status_t abn_framebuffer_initialize(const struct limine_framebuffer *fb)
{
    g_ready = false;

    if (fb == NULL || fb->address == NULL) {
        return ABN_INVALID_ARGUMENT;
    }
    if (fb->memory_model != LIMINE_FRAMEBUFFER_RGB) {
        return ABN_UNSUPPORTED;
    }
    /* Only byte-aligned pixel sizes are handled by this driver. */
    if (fb->bpp % 8 != 0 || fb->bpp < 8 || fb->bpp > 32) {
        return ABN_UNSUPPORTED;
    }
    if (fb->width == 0 || fb->height == 0 || fb->pitch < fb->width * (fb->bpp / 8)) {
        return ABN_ERROR;
    }

    g_pixels = (volatile uint8_t *)fb->address;
    g_info.width = (uint32_t)fb->width;
    g_info.height = (uint32_t)fb->height;
    g_info.pitch_bytes = (uint32_t)fb->pitch;
    g_info.bits_per_pixel = (uint32_t)fb->bpp;

    g_bytes_per_pixel = (uint8_t)(fb->bpp / 8);
    g_red_shift = fb->red_mask_shift;
    g_red_size = fb->red_mask_size;
    g_green_shift = fb->green_mask_shift;
    g_green_size = fb->green_mask_size;
    g_blue_shift = fb->blue_mask_shift;
    g_blue_size = fb->blue_mask_size;

    g_ready = true;
    return ABN_OK;
}

bool abn_framebuffer_is_ready(void)
{
    return g_ready;
}

const abn_framebuffer_info_t *abn_framebuffer_info(void)
{
    return &g_info;
}

/* Convert 8 bits per channel into the framebuffer's native encoding. */
static uint32_t encode_color(uint32_t rgb)
{
    uint32_t red = (rgb >> 16) & 0xFF;
    uint32_t green = (rgb >> 8) & 0xFF;
    uint32_t blue = rgb & 0xFF;

    red >>= (8 - g_red_size);
    green >>= (8 - g_green_size);
    blue >>= (8 - g_blue_size);

    return (red << g_red_shift) | (green << g_green_shift) | (blue << g_blue_shift);
}

static void write_pixel_raw(uint32_t x, uint32_t y, uint32_t encoded)
{
    volatile uint8_t *pixel = g_pixels + (size_t)y * g_info.pitch_bytes +
                              (size_t)x * g_bytes_per_pixel;
    for (uint8_t byte = 0; byte < g_bytes_per_pixel; byte++) {
        pixel[byte] = (uint8_t)(encoded >> (byte * 8));
    }
}

void abn_framebuffer_put_pixel(uint32_t x, uint32_t y, uint32_t rgb)
{
    if (!g_ready || x >= g_info.width || y >= g_info.height) {
        return;
    }
    write_pixel_raw(x, y, encode_color(rgb));
}

void abn_framebuffer_fill(uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t rgb)
{
    if (!g_ready || x >= g_info.width || y >= g_info.height) {
        return;
    }
    if (x + width > g_info.width) {
        width = g_info.width - x;
    }
    if (y + height > g_info.height) {
        height = g_info.height - y;
    }

    uint32_t encoded = encode_color(rgb);
    for (uint32_t row = 0; row < height; row++) {
        for (uint32_t column = 0; column < width; column++) {
            write_pixel_raw(x + column, y + row, encoded);
        }
    }
}

void abn_framebuffer_clear(uint32_t rgb)
{
    abn_framebuffer_fill(0, 0, g_info.width, g_info.height, rgb);
}

void abn_framebuffer_scroll_up(uint32_t pixel_rows, uint32_t fill_rgb)
{
    if (!g_ready || pixel_rows == 0) {
        return;
    }
    if (pixel_rows >= g_info.height) {
        abn_framebuffer_clear(fill_rgb);
        return;
    }

    size_t row_bytes = g_info.pitch_bytes;
    size_t moved_rows = g_info.height - pixel_rows;

    /* The framebuffer is volatile write-combining memory; copy row by row. */
    for (size_t row = 0; row < moved_rows; row++) {
        volatile uint8_t *dest = g_pixels + row * row_bytes;
        volatile uint8_t *src = g_pixels + (row + pixel_rows) * row_bytes;
        for (size_t byte = 0; byte < row_bytes; byte++) {
            dest[byte] = src[byte];
        }
    }

    abn_framebuffer_fill(0, (uint32_t)moved_rows, g_info.width, pixel_rows, fill_rgb);
}
