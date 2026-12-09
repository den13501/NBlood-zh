#!/usr/bin/env python3
"""Build NBlood zh-TW runtime data.

Reads the translation table (zh-tw/text/zh_tw.txt), collects every non-ASCII
character used by the translations, rasterizes them with the Cubic 11 pixel
font (no anti-aliasing) and writes:

    zh-tw/dist/zh_tw.txt   translation table (copied verbatim, UTF-8)
    zh-tw/dist/zh_tw.fnt   glyph bitmaps for the engine

zh_tw.fnt layout (little endian):
    char[4]  magic "BZHF"
    u16      version (1)
    u16      glyph count
    u8       cell height (all glyphs share it)
    u8[3]    reserved
    count x { u32 codepoint; u8 width; u8 height; u16 reserved; u32 offset }
             sorted by codepoint; offset is from the start of the file
    bitmaps  width*height bytes each, column-major (x*height + y) like Build
             tiles; 0 = transparent, 1 = ink

Requires Pillow. Usage:  python build_zh.py [--preview out.png]
"""

import argparse
import struct
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
FONT_PATH = ROOT / "fonts" / "Cubic_11.ttf"
TEXT_PATH = ROOT / "text" / "zh_tw.txt"
DIST = ROOT / "dist"

FONT_SIZE = 12  # Cubic 11 native pixel grid; renders crisp without AA


def parse_table(path):
    entries = []
    for lineno, raw in enumerate(path.read_text(encoding="utf-8-sig").splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if "=" not in line:
            sys.exit(f"{path.name}:{lineno}: missing '=': {raw}")
        key, value = line.split("=", 1)
        key, value = key.strip(), value.strip()
        if not key or not value:
            sys.exit(f"{path.name}:{lineno}: empty key or value: {raw}")
        entries.append((key, value))
    return entries


def render_glyph(font, ch):
    canvas = Image.new("L", (FONT_SIZE * 2, FONT_SIZE * 2), 0)
    draw = ImageDraw.Draw(canvas)
    draw.fontmode = "1"  # 1-bit rendering, no anti-aliasing
    draw.text((0, 0), ch, font=font, fill=255)
    advance = int(round(font.getlength(ch)))
    return canvas, advance


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--preview", help="write an enlarged preview PNG of all glyphs")
    args = ap.parse_args()

    entries = parse_table(TEXT_PATH)
    chars = sorted({c for _, v in entries for c in v if ord(c) >= 0x80})
    font = ImageFont.truetype(str(FONT_PATH), FONT_SIZE)

    rendered = []
    top, bottom = FONT_SIZE * 2, 0
    for ch in chars:
        img, advance = render_glyph(font, ch)
        bbox = img.getbbox()
        if bbox is None:
            print(f"warning: font has no glyph for U+{ord(ch):04X} {ch!r}", file=sys.stderr)
            continue
        top, bottom = min(top, bbox[1]), max(bottom, bbox[3])
        rendered.append((ch, img, advance, bbox))

    cell_h = bottom - top
    glyphs = []
    for ch, img, advance, bbox in rendered:
        # Keep the font's own left bearing and advance so spacing matches
        # the design; crop vertically to the shared band so every glyph
        # sits on the same baseline.
        width = max(advance, bbox[2])
        px = img.load()
        data = bytearray(width * cell_h)
        for x in range(width):
            for y in range(cell_h):
                if px[x, y + top]:
                    data[x * cell_h + y] = 1
        glyphs.append((ord(ch), width, cell_h, bytes(data)))

    DIST.mkdir(exist_ok=True)
    header = struct.pack("<4sHHB3x", b"BZHF", 1, len(glyphs), cell_h)
    table_size = len(glyphs) * 12
    offset = len(header) + table_size
    table, blob = bytearray(), bytearray()
    for cp, w, h, data in glyphs:
        table += struct.pack("<IBBHI", cp, w, h, 0, offset + len(blob))
        blob += data
    (DIST / "zh_tw.fnt").write_bytes(header + table + blob)
    (DIST / "zh_tw.txt").write_bytes(TEXT_PATH.read_bytes())

    print(f"{len(entries)} strings, {len(glyphs)} glyphs, cell height {cell_h}px "
          f"-> {DIST / 'zh_tw.fnt'} ({len(header) + len(table) + len(blob)} bytes)")

    if args.preview:
        per_row = 32
        rows = (len(glyphs) + per_row - 1) // per_row
        prev = Image.new("L", (per_row * 14, max(rows, 1) * (cell_h + 2)), 0)
        for i, (cp, w, h, data) in enumerate(glyphs):
            ox, oy = (i % per_row) * 14, (i // per_row) * (cell_h + 2)
            for x in range(w):
                for y in range(h):
                    if data[x * h + y]:
                        prev.putpixel((ox + x, oy + y), 255)
        prev.resize((prev.width * 4, prev.height * 4), Image.NEAREST).save(args.preview)
        print(f"preview -> {args.preview}")


if __name__ == "__main__":
    main()
