"""Adds the images of Windows NT 3.x to an icon file.

Usage: nt3_icon.py <input.ico> <output.ico> [<images.ico>]

The Program Manager of Windows NT 3.x shows a 32x32 image with 16
colours. For an icon without one, this script makes the 32x32 and 16x16
images with the 16 standard colours from the BMP images of that size with
the most colours, and puts them in front of the original images, which
stay for later systems. An icon that has such an image is copied.

The images get the style of the icons of that time: each colour becomes
the standard colour of its hue (a grey by its lightness), without
dithering, and the figure gets a black outline. With <images.ico> (for
example an earlier icon of the program), its 16-colour images of 32x32
and 16x16 pixels are taken instead.
"""
import colorsys
import struct
import sys

# The 16 colours of the standard palette.
PALETTE = [(0, 0, 0), (128, 0, 0), (0, 128, 0), (128, 128, 0), (0, 0, 128), (128, 0, 128), (0, 128, 128),
           (192, 192, 192), (128, 128, 128), (255, 0, 0), (0, 255, 0), (255, 255, 0), (0, 0, 255),
           (255, 0, 255), (0, 255, 255), (255, 255, 255)]


def entries(data):
    if struct.unpack_from('<HH', data, 0) != (0, 1):
        sys.exit('%s: not an icon file' % sys.argv[1])
    out = []
    for i in range(struct.unpack_from('<H', data, 4)[0]):
        w, h, colors, _, planes, bits, size, offset = struct.unpack_from('<BBBBHHII', data, 6 + 16 * i)
        out.append((w or 256, h or 256, colors, planes, bits, data[offset:offset + size]))
    return out


def header_bits(image):
    return 32 if image[:4] == b'\x89PNG' else struct.unpack_from('<H', image, 14)[0]


def row_size(width, bits):
    return (width * bits + 31) // 32 * 4


def pixels(image):
    """The colours and the opacity (0 to 255) of a BMP image, top row
    first; None for a PNG image."""
    if image[:4] == b'\x89PNG':
        return None
    size, width, height2, _, bits = struct.unpack_from('<IiiHH', image, 0)
    height = height2 // 2
    colors = struct.unpack_from('<I', image, 32)[0] or (1 << bits if bits <= 8 else 0)
    palette = [tuple(image[size + 4 * i + 2 - c] for c in range(3)) for i in range(colors)]
    xor = size + 4 * colors
    mask = xor + row_size(width, bits) * height
    has_alpha = bits == 32 and any(image[xor + 4 * i + 3] for i in range(width * height))
    out = []
    for y in range(height - 1, -1, -1):
        row = xor + row_size(width, bits) * y
        mask_row = mask + row_size(width, 1) * y
        line = []
        for x in range(width):
            if bits <= 8:
                byte = image[row + x * bits // 8]
                index = (byte >> (8 - bits - (x * bits) % 8)) & ((1 << bits) - 1)
                rgb = palette[index]
            else:
                p = row + x * (bits // 8)
                rgb = (image[p + 2], image[p + 1], image[p])
            if has_alpha:
                alpha = image[row + 4 * x + 3]
            else:
                alpha = 0 if (image[mask_row + x // 8] >> (7 - x % 8)) & 1 else 255
            line.append((rgb, alpha))
        out.append(line)
    return out


# The hues of the standard colours (upper limit in degrees, dark and bright
# index); orange counts as red.
HUES = ((45, 1, 9), (75, 3, 11), (165, 2, 10), (195, 6, 14), (270, 4, 12), (345, 5, 13), (361, 1, 9))


def standard_colour(rgb, alpha):
    """The index of the standard colour for a colour that covers the white
    background of the Program Manager by alpha."""
    rgb = [(c * alpha + 255 * (255 - alpha)) / 255 / 255 for c in rgb]
    hue, saturation, value = colorsys.rgb_to_hsv(*rgb)
    if saturation < 0.25 or value < 0.2:
        return 0 if value < 0.2 else 8 if value < 0.55 else 7 if value < 0.85 else 15
    for limit, dark, bright in HUES:
        if hue * 360 < limit:
            return bright if value >= 0.8 else dark


def standard_image(source):
    """The indexes of the standard colours, None for transparent, with a
    black outline around the figure."""
    height, width = len(source), len(source[0])
    image = [[standard_colour(rgb, alpha) if alpha >= 128 else None for rgb, alpha in line] for line in source]
    outlined = [line[:] for line in image]
    for y in range(height):
        for x in range(width):
            if image[y][x] is None and any(0 <= y + dy < height and 0 <= x + dx < width
                                           and image[y + dy][x + dx] is not None
                                           for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                outlined[y][x] = 0
    return outlined


def image_16(source):
    """A BMP image with the 16 standard colours."""
    height, width = len(source), len(source[0])
    xor, mask = bytearray(), bytearray()
    for line in reversed(standard_image(source)):
        row, bits = bytearray(row_size(width, 4)), bytearray(row_size(width, 1))
        for x, index in enumerate(line):
            if index is None:
                bits[x // 8] |= 0x80 >> (x % 8)
            else:
                row[x // 2] |= index << (4 if x % 2 == 0 else 0)
        xor += row
        mask += bits
    header = struct.pack('<IiiHHIIiiII', 40, width, 2 * height, 1, 4, 0, len(xor) + len(mask), 0, 0, 16, 0)
    palette = b''.join(bytes((b, g, r, 0)) for r, g, b in PALETTE)
    return header + palette + bytes(xor) + bytes(mask)


def main():
    data = open(sys.argv[1], 'rb').read()
    images = entries(data)
    if any(w == 32 and h == 32 and header_bits(image) <= 4 for w, h, _, _, _, image in images):
        open(sys.argv[2], 'wb').write(data)
        return
    new = []
    if len(sys.argv) > 3:
        new = [(w, h, 16, 1, 4, image) for w, h, _, _, _, image in entries(open(sys.argv[3], 'rb').read())
               if (w, h) in ((32, 32), (16, 16)) and header_bits(image) == 4]
    for size in (32, 16) if not new else ():
        candidates = [(header_bits(image), image) for w, h, _, _, _, image in images
                      if w == size and h == size and image[:4] != b'\x89PNG']
        if candidates:
            source = pixels(max(candidates, key=lambda c: c[0])[1])
            new.append((size, size, 16, 1, 4, image_16(source)))
    if not new:
        sys.exit('%s: no 32x32 or 16x16 BMP image' % sys.argv[1])
    images = new + images
    out = bytearray(struct.pack('<HHH', 0, 1, len(images)))
    offset = 6 + 16 * len(images)
    for w, h, colors, planes, bits, image in images:
        out += struct.pack('<BBBBHHII', w % 256, h % 256, colors % 256, 0, planes, bits, len(image), offset)
        offset += len(image)
    for image in images:
        out += image[5]
    open(sys.argv[2], 'wb').write(bytes(out))


if __name__ == '__main__':
    main()
