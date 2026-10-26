#!/usr/bin/env python3
"""Makes the image files of the "Old Moon" branding from the source image.

Usage: make_icons.py [source PNG] [output directory]
       default output: the branding directory of the submodule
       (src/palemoon/branding/oldmoon)

Output: firefox.ico (16, 32 and 48 pixels, each with the 16 colours of
VGA and with 256 colours, as uncompressed bitmaps: the formats that
Windows NT 3.51 reads) and the PNG files that the branding directory of
Pale Moon has. The results are in the repository (oldmoon/); run this
script again only after a change of the source image. Needs Pillow.
"""
import os
import struct
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
VGA = [(0, 0, 0), (128, 0, 0), (0, 128, 0), (128, 128, 0),
       (0, 0, 128), (128, 0, 128), (0, 128, 128), (192, 192, 192),
       (128, 128, 128), (255, 0, 0), (0, 255, 0), (255, 255, 0),
       (0, 0, 255), (255, 0, 255), (0, 255, 255), (255, 255, 255)]
PNG_FILES = {
    "default16.png": 16, "default32.png": 32, "default48.png": 48,
    "mozicon128.png": 128, "content/icon48.png": 48,
    "content/icon64.png": 64, "content/about-logo.png": 192,
    "content/about-logo@2x.png": 384,
}


def load_picture(path):
    """The framed picture without the white area around it, as RGBA."""
    image = Image.open(path).convert("RGB")
    dark = image.convert("L").point(lambda v: 255 if v < 235 else 0)
    image = image.crop(dark.getbbox()).convert("RGBA")
    for corner in ((0, 0), (image.width - 1, 0), (0, image.height - 1),
                   (image.width - 1, image.height - 1)):
        if min(image.getpixel(corner)[:3]) >= 235:
            ImageDraw.floodfill(image, corner, (255, 255, 255, 0), thresh=40)
    return image


def scaled(picture, size):
    image = picture.resize((size, size), Image.LANCZOS)
    alpha = image.getchannel("A").point(lambda v: 255 if v >= 128 else 0)
    image.putalpha(alpha)
    return image


def bitmap_entry(image, colours):
    """One icon image: header, colour table, pixel rows, mask rows."""
    size = image.width
    rgb = Image.new("RGB", image.size, (0, 0, 0))
    rgb.paste(image, mask=image.getchannel("A"))
    if colours == 16:
        palette_image = Image.new("P", (1, 1))
        palette_image.putpalette([c for colour in VGA for c in colour] + [0] * (768 - 48))
        indexed = rgb.quantize(palette=palette_image, dither=Image.NONE)
        palette, bits = VGA, 4
    else:
        indexed = rgb.quantize(colors=256, dither=Image.NONE)
        flat = indexed.getpalette()[:768]
        flat += [0] * (768 - len(flat))
        palette, bits = [tuple(flat[i:i + 3]) for i in range(0, 768, 3)], 8
    pixels = indexed.load()
    alpha = image.getchannel("A").load()
    row_bytes = ((size * bits + 31) // 32) * 4
    mask_bytes = ((size + 31) // 32) * 4
    colour_rows, mask_rows = bytearray(), bytearray()
    for y in range(size - 1, -1, -1):
        row, mask = bytearray(row_bytes), bytearray(mask_bytes)
        for x in range(size):
            if alpha[x, y] == 0:
                mask[x // 8] |= 0x80 >> (x % 8)
                continue
            if bits == 4:
                row[x // 2] |= pixels[x, y] << (0 if x % 2 else 4)
            else:
                row[x] = pixels[x, y]
        colour_rows += row
        mask_rows += mask
    header = struct.pack("<IiiHHIIiiII", 40, size, size * 2, 1, bits, 0,
                         len(colour_rows) + len(mask_rows), 0, 0, 0, 0)
    table = b"".join(struct.pack("<BBBB", b, g, r, 0) for r, g, b in palette)
    return header + table + bytes(colour_rows) + bytes(mask_rows)


def write_icon(picture, path):
    entries = [(size, colours, bitmap_entry(scaled(picture, size), colours))
               for colours in (16, 256) for size in (32, 16, 48)]
    offset = 6 + 16 * len(entries)
    directory = struct.pack("<HHH", 0, 1, len(entries))
    for size, colours, data in entries:
        directory += struct.pack("<BBBBHHII", size, size, colours % 256, 0, 1,
                                 4 if colours == 16 else 8, len(data), offset)
        offset += len(data)
    with open(path, "wb") as output:
        output.write(directory + b"".join(data for _, _, data in entries))


def main():
    source = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "oldmoon-icon-source.png")
    target = sys.argv[2] if len(sys.argv) > 2 else os.path.join(HERE, "..", "src", "palemoon", "branding", "oldmoon")
    picture = load_picture(source)
    os.makedirs(os.path.join(target, "content"), exist_ok=True)
    write_icon(picture, os.path.join(target, "firefox.ico"))
    for name, size in PNG_FILES.items():
        scaled(picture, size).save(os.path.join(target, name), optimize=True)


if __name__ == "__main__":
    main()
