#!/usr/bin/env python3
"""Generate the ABN OS 8x16 console font.

Rasterizes printable ASCII (0x20..0x7E) from DejaVu Sans Mono into a fixed
8x16 1-bit-per-pixel bitmap table and writes src/drivers/font8x16.c.

The generated file is committed so that building ABN OS never requires
Python, Pillow or any font to be installed. Re-run only when the font must
change:

    python3 tools/genfont.py

DejaVu fonts are distributed under the Bitstream Vera / Arev license, which
permits derivative works such as this bitmap table.
"""

import os
import sys

try:
    from PIL import Image, ImageDraw, ImageFont
except ImportError:  # pragma: no cover - developer tool
    sys.exit("Pillow is required: pip install pillow")

FONT_PATH = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
GLYPH_WIDTH = 8
GLYPH_HEIGHT = 16
FIRST_CHAR = 0x20
LAST_CHAR = 0x7E
PIXEL_SIZE = 15  # point size that fits DejaVu Sans Mono into an 8x16 cell
BASELINE_Y = -2  # vertical offset applied when drawing into the cell
THRESHOLD = 128

OUTPUT = os.path.join(os.path.dirname(__file__), "..", "src", "drivers", "font8x16.c")

HEADER = """/*
 * ABN OS - 8x16 console font bitmaps.
 *
 * GENERATED FILE - do not edit by hand. Regenerate with tools/genfont.py.
 *
 * Rasterized from DejaVu Sans Mono (Bitstream Vera / Arev license).
 * Covers printable ASCII 0x20..0x7E; every other code point renders as a
 * blank cell.
 */
#include <kernel/font.h>

const uint8_t abn_font8x16[ABN_FONT_GLYPH_COUNT][ABN_FONT_HEIGHT] = {
"""

FOOTER = """};
"""


def render(codepoint, font):
    image = Image.new("L", (GLYPH_WIDTH, GLYPH_HEIGHT), 0)
    draw = ImageDraw.Draw(image)
    draw.text((0, BASELINE_Y), chr(codepoint), fill=255, font=font)
    rows = []
    for y in range(GLYPH_HEIGHT):
        bits = 0
        for x in range(GLYPH_WIDTH):
            if image.getpixel((x, y)) >= THRESHOLD:
                bits |= 0x80 >> x
        rows.append(bits)
    return rows


def main():
    font = ImageFont.truetype(FONT_PATH, PIXEL_SIZE)
    lines = [HEADER]
    for codepoint in range(FIRST_CHAR, LAST_CHAR + 1):
        rows = render(codepoint, font)
        label = chr(codepoint) if codepoint != 0x5C else "backslash"
        packed = ", ".join(f"0x{value:02X}" for value in rows)
        lines.append(f"    {{ {packed} }}, /* 0x{codepoint:02X} '{label}' */\n")
    lines.append(FOOTER)

    with open(os.path.abspath(OUTPUT), "w", encoding="utf-8") as handle:
        handle.write("".join(lines))
    print(f"wrote {os.path.abspath(OUTPUT)}")


if __name__ == "__main__":
    main()
