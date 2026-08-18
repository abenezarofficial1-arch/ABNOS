/*
 * ABN OS - framebuffer text console.
 */
#include <kernel/console.h>
#include <kernel/font.h>
#include <kernel/framebuffer.h>
#include <kernel/string.h>

#define ABN_CONSOLE_MARGIN_X 8
#define ABN_CONSOLE_MARGIN_Y 8
#define ABN_CONSOLE_BACKGROUND 0x00050A14
#define ABN_CONSOLE_FOREGROUND 0x00D8E4F0
#define ABN_CONSOLE_TAB_WIDTH 4

static bool g_ready;
static uint32_t g_columns;
static uint32_t g_rows;
static uint32_t g_cursor_column;
static uint32_t g_cursor_row;
static uint32_t g_foreground = ABN_CONSOLE_FOREGROUND;

abn_status_t abn_console_initialize(void)
{
    g_ready = false;

    if (!abn_framebuffer_is_ready()) {
        return ABN_NOT_READY;
    }

    const abn_framebuffer_info_t *info = abn_framebuffer_info();
    uint32_t usable_width = info->width - (2 * ABN_CONSOLE_MARGIN_X);
    uint32_t usable_height = info->height - (2 * ABN_CONSOLE_MARGIN_Y);

    if (usable_width < ABN_FONT_WIDTH || usable_height < ABN_FONT_HEIGHT) {
        return ABN_UNSUPPORTED;
    }

    g_columns = usable_width / ABN_FONT_WIDTH;
    g_rows = usable_height / ABN_FONT_HEIGHT;
    g_cursor_column = 0;
    g_cursor_row = 0;
    g_ready = true;

    abn_console_clear();
    return ABN_OK;
}

bool abn_console_is_ready(void) { return g_ready; }
uint32_t abn_console_columns(void) { return g_columns; }
uint32_t abn_console_rows(void) { return g_rows; }

void abn_console_set_color(uint32_t foreground_rgb) { g_foreground = foreground_rgb; }
uint32_t abn_console_get_color(void) { return g_foreground; }

void abn_console_clear(void)
{
    if (!g_ready) {
        return;
    }
    abn_framebuffer_clear(ABN_CONSOLE_BACKGROUND);
    g_cursor_column = 0;
    g_cursor_row = 0;
}

static void draw_glyph(char c, uint32_t column, uint32_t row)
{
    if (c < ABN_FONT_FIRST_CHAR || c > ABN_FONT_LAST_CHAR) {
        return;
    }

    const uint8_t *glyph = abn_font8x16[(uint8_t)c - ABN_FONT_FIRST_CHAR];
    uint32_t origin_x = ABN_CONSOLE_MARGIN_X + column * ABN_FONT_WIDTH;
    uint32_t origin_y = ABN_CONSOLE_MARGIN_Y + row * ABN_FONT_HEIGHT;

    for (uint32_t y = 0; y < ABN_FONT_HEIGHT; y++) {
        uint8_t bits = glyph[y];
        for (uint32_t x = 0; x < ABN_FONT_WIDTH; x++) {
            if (bits & (0x80u >> x)) {
                abn_framebuffer_put_pixel(origin_x + x, origin_y + y, g_foreground);
            }
        }
    }
}

static void newline(void)
{
    g_cursor_column = 0;
    g_cursor_row++;
    if (g_cursor_row >= g_rows) {
        abn_framebuffer_scroll_up(ABN_FONT_HEIGHT, ABN_CONSOLE_BACKGROUND);
        g_cursor_row = g_rows - 1;
    }
}

void abn_console_putchar(char c)
{
    if (!g_ready) {
        return;
    }

    switch (c) {
    case '\n':
        newline();
        return;
    case '\r':
        g_cursor_column = 0;
        return;
    case '\t':
        for (uint32_t i = 0; i < ABN_CONSOLE_TAB_WIDTH; i++) {
            abn_console_putchar(' ');
        }
        return;
    case '\b':
        if (g_cursor_column > 0) {
            g_cursor_column--;
            abn_framebuffer_fill(ABN_CONSOLE_MARGIN_X + g_cursor_column * ABN_FONT_WIDTH,
                                 ABN_CONSOLE_MARGIN_Y + g_cursor_row * ABN_FONT_HEIGHT,
                                 ABN_FONT_WIDTH, ABN_FONT_HEIGHT, ABN_CONSOLE_BACKGROUND);
        }
        return;
    default:
        break;
    }

    if (g_cursor_column >= g_columns) {
        newline();
    }
    draw_glyph(c, g_cursor_column, g_cursor_row);
    g_cursor_column++;
}

void abn_console_write(const char *text, size_t length)
{
    if (text == NULL) {
        return;
    }
    for (size_t i = 0; i < length; i++) {
        abn_console_putchar(text[i]);
    }
}
