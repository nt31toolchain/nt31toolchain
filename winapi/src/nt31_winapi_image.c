/* LoadImage on Windows NT 3.x: Windows NT 3.1 does not have it, and that of
   Windows NT 3.51 cannot read a file. Bitmaps, icons and cursors of
   resources come from LoadBitmap, LoadIcon and LoadCursor; a bitmap file
   (LR_LOADFROMFILE) is read here. A bitmap gets the size width x height if
   they are not 0; icons and cursors keep the size of the system. */
#include <windows.h>

static HBITMAP stretched(HDC screen, int width, int height, const BITMAPINFO *info, const void *bits, HBITMAP source)
{
    HDC target = CreateCompatibleDC(screen), from = source != NULL ? CreateCompatibleDC(screen) : NULL;
    HBITMAP bitmap = CreateCompatibleBitmap(screen, width, height);
    BITMAP size;

    if (target != NULL && bitmap != NULL && (source == NULL || from != NULL)) {
        HGDIOBJ previous = SelectObject(target, bitmap);
        SetStretchBltMode(target, COLORONCOLOR);
        if (source == NULL) {
            int h = info->bmiHeader.biHeight;
            StretchDIBits(target, 0, 0, width, height, 0, 0, info->bmiHeader.biWidth, h < 0 ? -h : h, bits, info,
                          DIB_RGB_COLORS, SRCCOPY);
        } else {
            HGDIOBJ old = SelectObject(from, source);
            GetObjectA(source, sizeof size, &size);
            StretchBlt(target, 0, 0, width, height, from, 0, 0, size.bmWidth, size.bmHeight, SRCCOPY);
            SelectObject(from, old);
        }
        SelectObject(target, previous);
    }
    if (from != NULL)
        DeleteDC(from);
    if (target != NULL)
        DeleteDC(target);
    return bitmap;
}

/* The file goes 2 bytes into the buffer: the file header of 14 bytes would
   put the bitmap information at an address that a MIPS processor cannot
   read. */
static HBITMAP bitmap_file(HANDLE file, int width, int height)
{
    DWORD size = GetFileSize(file, NULL), read;
    BYTE *buffer = size != 0xFFFFFFFF ? (BYTE *)GlobalAlloc(GPTR, size + 2) : NULL, *data;
    HBITMAP bitmap = NULL;

    if (buffer == NULL)
        return NULL;
    data = buffer + 2;
    if (ReadFile(file, data, size, &read, NULL) && read == size &&
        size > sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) && ((BITMAPFILEHEADER *)data)->bfType == 0x4D42 &&
        ((BITMAPFILEHEADER *)data)->bfOffBits < size) {
        BITMAPINFO *info = (BITMAPINFO *)(data + sizeof(BITMAPFILEHEADER));
        BYTE *bits = data + ((BITMAPFILEHEADER *)data)->bfOffBits;
        HDC screen = GetDC(NULL);
        int w = info->bmiHeader.biWidth, h = info->bmiHeader.biHeight < 0 ? -info->bmiHeader.biHeight
                                                                            : info->bmiHeader.biHeight;

        if ((width == 0 || width == w) && (height == 0 || height == h))
            bitmap = CreateDIBitmap(screen, &info->bmiHeader, CBM_INIT, bits, info, DIB_RGB_COLORS);
        else
            bitmap = stretched(screen, width ? width : w, height ? height : h, info, bits, NULL);
        ReleaseDC(NULL, screen);
    } else {
        SetLastError(ERROR_INVALID_DATA);
    }
    GlobalFree(buffer);
    return bitmap;
}

HANDLE WINAPI nt31_load_image(HINSTANCE instance, const void *name, UINT type, int width, int height, UINT flags,
                              BOOL wide)
{
    if (flags & LR_LOADFROMFILE) {
        HANDLE file;
        HBITMAP bitmap;

        if (type != IMAGE_BITMAP) {
            SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
            return NULL;
        }
        file = wide ? CreateFileW((LPCWSTR)name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL)
                    : CreateFileA((LPCSTR)name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        if (file == INVALID_HANDLE_VALUE)
            return NULL;
        bitmap = bitmap_file(file, width, height);
        CloseHandle(file);
        return bitmap;
    }
    switch (type) {
    case IMAGE_BITMAP: {
        HBITMAP bitmap = wide ? LoadBitmapW(instance, (LPCWSTR)name) : LoadBitmapA(instance, (LPCSTR)name);
        BITMAP size;

        if (bitmap != NULL && (width != 0 || height != 0) && GetObjectA(bitmap, sizeof size, &size) &&
            ((width != 0 && width != size.bmWidth) || (height != 0 && height != size.bmHeight))) {
            HDC screen = GetDC(NULL);
            HBITMAP copy = stretched(screen, width ? width : size.bmWidth, height ? height : size.bmHeight, NULL,
                                     NULL, bitmap);
            ReleaseDC(NULL, screen);
            DeleteObject(bitmap);
            bitmap = copy;
        }
        return bitmap;
    }
    case IMAGE_ICON:
        return wide ? LoadIconW(instance, (LPCWSTR)name) : LoadIconA(instance, (LPCSTR)name);
    case IMAGE_CURSOR:
        return wide ? LoadCursorW(instance, (LPCWSTR)name) : LoadCursorA(instance, (LPCSTR)name);
    default:
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
}
