"""Makes the icon of the installer for Windows hosts from the icon of the
project: cmake/nt31-toolchain.ico from docs/nt31-toolchain-icon.svg, with
the sizes 16 to 256 pixels as BMP images. Run it after a change of the SVG
file; it needs CairoSVG and Pillow (pip install cairosvg pillow).

Usage: make_icon.py"""
import io
import os

import cairosvg
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIZES = (16, 24, 32, 48, 64, 128, 256)

png = cairosvg.svg2png(url=os.path.join(ROOT, 'docs', 'nt31-toolchain-icon.svg'), output_width=256, output_height=256)
image = Image.open(io.BytesIO(png)).convert('RGBA')
image.save(os.path.join(ROOT, 'cmake', 'nt31-toolchain.ico'), sizes=[(s, s) for s in SIZES], bitmap_format='bmp')
