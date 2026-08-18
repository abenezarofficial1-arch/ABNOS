/*
 * ABN OS - console font.
 *
 * One byte per pixel row, most significant bit leftmost. Only printable
 * ASCII is covered; see tools/genfont.py.
 */
#ifndef KERNEL_FONT_H
#define KERNEL_FONT_H

#include <abn/types.h>

#define ABN_FONT_WIDTH       8
#define ABN_FONT_HEIGHT      16
#define ABN_FONT_FIRST_CHAR  0x20
#define ABN_FONT_LAST_CHAR   0x7E
#define ABN_FONT_GLYPH_COUNT (ABN_FONT_LAST_CHAR - ABN_FONT_FIRST_CHAR + 1)

extern const uint8_t abn_font8x16[ABN_FONT_GLYPH_COUNT][ABN_FONT_HEIGHT];

#endif /* KERNEL_FONT_H */
