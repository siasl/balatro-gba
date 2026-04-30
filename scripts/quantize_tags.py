#!/usr/bin/env python3
"""One-shot processor for graphics/tags.png.

Reads the user's tags.png (24 tags arranged left-to-right) and rewrites it as
a GBA-friendly 8-bit indexed PNG of size 192x8 (24 tags x 8 px, contiguous),
where tag i occupies columns [i*8, i*8+8) and uses palette indices in
[(i % 16) * 16, (i % 16) * 16 + 16). Within each tag's 16-entry sub-palette,
slot 0 is fully transparent and slots 1..15 hold the 15 colors that best
approximate that tag's pixels.

Tags 16..23 reuse the same sub-palette banks as tags 0..7 (palette index =
tag index modulo 16). They get their own quantization pass (palette entries
are just overwritten in their bank), so when we later display tag i at
runtime, we copy its 16-entry sub-palette into the OBJ palette bank reserved
for tags before drawing.

Run from the repo root:
    python3 scripts/quantize_tags.py

Output: graphics/tags.png (overwritten with the processed version).
The original is preserved as graphics/tags_original.png by the caller.
"""

import sys
from pathlib import Path

from PIL import Image

REPO_ROOT = Path(__file__).resolve().parent.parent
SRC_PATH = REPO_ROOT / "graphics" / "tags.png"

NUM_TAGS = 24
TAG_W = 8
TAG_H = 8

# Supported source layouts:
# - 484x16: original wiki strip, 16x16 glyphs with a 4px lead and 4px gaps.
# - 384x8: 8x8 glyphs centered in old 16px slots.
# - 192x8: already-normalized 8x8 contiguous strip.
SOURCE_LAYOUTS = {
    (484, 16): (4, 20, 16, 16),
    (384, 8): (4, 16, 8, 8),
    (192, 8): (0, 8, 8, 8),
}

DST_W = NUM_TAGS * TAG_W  # 192
DST_H = TAG_H

PALETTE_BANKS = 16
COLORS_PER_BANK = 16
RESERVED_TRANSPARENT_INDEX = 0


def main() -> int:
    src = Image.open(SRC_PATH).convert("RGBA")
    layout = SOURCE_LAYOUTS.get(src.size)
    if layout is None:
        print(
            f"unexpected source size {src.size}, expected one of "
            f"{', '.join(str(size) for size in SOURCE_LAYOUTS)}",
            file=sys.stderr,
        )
        return 1
    src_lead_x, src_period_x, src_tag_w, src_tag_h = layout

    # Build a flat 256-entry palette (RGB triplets) starting all-zero.
    flat_palette = [0] * (256 * 3)
    # Indices reserved as transparent: every bank's slot 0.
    transparency_indices = list(range(0, 256, COLORS_PER_BANK))

    # Output image: 8-bit indexed, 192x8, all zero (transparent).
    dst = Image.new("P", (DST_W, DST_H), color=RESERVED_TRANSPARENT_INDEX)

    for tag_idx in range(NUM_TAGS):
        bank = tag_idx % PALETTE_BANKS
        bank_base = bank * COLORS_PER_BANK

        # Crop the tag glyph from the source strip. Old 16x16 source art is
        # downsampled so the runtime and grit output stay one tile per tag.
        x0 = src_lead_x + tag_idx * src_period_x
        glyph = src.crop((x0, 0, x0 + src_tag_w, src_tag_h))
        if glyph.size != (TAG_W, TAG_H):
            glyph = glyph.resize((TAG_W, TAG_H), Image.Resampling.NEAREST)

        # Build a paletted version with up to 15 colors + transparency.
        # Quantize only the opaque pixels.
        glyph_rgb = glyph.convert("RGB")
        # Use median-cut quantization to 15 colors. Pillow returns "P" mode.
        quantized = glyph_rgb.quantize(colors=15, method=Image.Quantize.MEDIANCUT)
        q_palette = quantized.getpalette()  # 256*3 entries; first 15*3 are valid.

        # Combine alpha mask: anywhere the original alpha is 0, force index 0
        # (transparent). Otherwise use 1 + quantized_index, mapped into the
        # tag's sub-palette bank.
        alpha = glyph.split()[3]
        q_pixels = quantized.load()
        a_pixels = alpha.load()
        for y in range(TAG_H):
            for x in range(TAG_W):
                if a_pixels[x, y] == 0:
                    dst.putpixel((tag_idx * TAG_W + x, y), RESERVED_TRANSPARENT_INDEX)
                else:
                    local_color = q_pixels[x, y]  # 0..14
                    # Map onto bank slots 1..15.
                    global_idx = bank_base + 1 + local_color
                    dst.putpixel((tag_idx * TAG_W + x, y), global_idx)

        # Write the 15 quantized colors into bank slots 1..15 of the flat palette.
        for slot in range(15):
            r = q_palette[slot * 3 + 0]
            g = q_palette[slot * 3 + 1]
            b = q_palette[slot * 3 + 2]
            flat_palette[(bank_base + 1 + slot) * 3 + 0] = r
            flat_palette[(bank_base + 1 + slot) * 3 + 1] = g
            flat_palette[(bank_base + 1 + slot) * 3 + 2] = b

    # Force sub-palette slot 0 of every bank to a sentinel transparent color
    # (chosen as fully magenta so the artist can spot leaks; runtime never
    # actually reads this color because pixel index 0 means "transparent").
    for ti in transparency_indices:
        flat_palette[ti * 3 + 0] = 0xFF
        flat_palette[ti * 3 + 1] = 0x00
        flat_palette[ti * 3 + 2] = 0xFF

    dst.putpalette(flat_palette)

    # Mark a single transparent index for the PNG itself. We pick index 0;
    # since every bank also has slot 0 transparent, a single tRNS chunk works
    # because PIL only supports one transparent index in palette mode.
    # (grit reads the palette colors, not the tRNS chunk, so the runtime path
    # uses slot 0 of each bank as transparent regardless.)
    dst.save(SRC_PATH, transparency=RESERVED_TRANSPARENT_INDEX, optimize=False)
    print(
        f"wrote {SRC_PATH.relative_to(REPO_ROOT)} "
        f"({DST_W}x{DST_H}, 8-bit indexed, {NUM_TAGS} 8x8 tags x 16-color sub-palettes)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
