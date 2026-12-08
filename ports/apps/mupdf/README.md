# MuPDF for Windows NT 3.x

MuPDF (<https://mupdf.com>, version 1.28.6), the viewer and tool for PDF,
XPS, EPUB, CBZ and other documents, built for Windows NT 3.1 and later:
the viewer `mupdf.exe` and the command line tool `mutool.exe`. The
submodule `src` is the source of MuPDF with small changes for these
systems (see [../../CHANGES.md](../../CHANGES.md)); its own submodules in
`thirdparty/`
(FreeType, HarfBuzz, jbig2dec, lcms2, OpenJPEG, MuJS, gumbo-parser,
extract, brotli, cmark-gfm) are necessary:

```
git -C ports/apps/mupdf/src submodule update --init --depth 1 \
  thirdparty/jbig2dec thirdparty/mujs thirdparty/freetype thirdparty/gumbo-parser \
  thirdparty/harfbuzz thirdparty/lcms2 thirdparty/openjpeg thirdparty/extract \
  thirdparty/brotli thirdparty/cmark-gfm
```

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target mupdf
```

The results are in `<build>/dist/mupdf`, and an installer in
`<build>/dist/installers`.

## State

Windows NT 3.1 for i386: `mutool info` and `mutool draw` work with a
PDF page and with EPUB pages (text, fonts, links), and the viewer shows a
PDF file (`results/mupdf-nt31-i386.png`,
`results/mutool-epub-nt31-i386.png`).

Windows NT 3.51 for MIPS: the viewer shows a PDF file
(`results/mupdf-nt351-mips.png`). Windows NT 3.1 for Alpha: `mutool`
works. PowerPC: built, not tested.

Not tested: XPS, CBZ, forms, printing, files of more than a few MB.

## How it is done

- The makefile of MuPDF builds the libraries and `mutool`; `port.cmake`
  links the viewer (`platform/x11/win_main.c`), which only the Visual
  Studio project of MuPDF builds.
- zlib and libjpeg are the ports of this project; the other libraries
  are the copies of MuPDF.
- No SSE code (`ARCH_HAS_SSE=0`): Windows NT 3.x does not keep the SSE
  registers in a thread switch.
- lcms2 aligns its own allocations to 8 bytes (`CMS_PTR_ALIGNMENT=8`):
  it keeps doubles in them, and MIPS stops at a double that is aligned
  to 4 bytes only (colour management of each page).
- The fonts of MuPDF are in the programs (about 40 MB each).

## Limits on Windows NT 3.x

- One thread: no background rendering.
- The viewer saves a file with `DeleteFile` and `MoveFile` (no
  `ReplaceFile`).
