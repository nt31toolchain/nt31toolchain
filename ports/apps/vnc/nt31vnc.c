/*
 * VNC server for the Windows NT 3.x desktop, built on LibVNCServer.
 *
 * The program polls the screen with GDI, sends the changed areas to the
 * viewers and gives their keyboard and pointer events to the system. It
 * needs no hook DLL and no driver. Usage:
 *
 *   nt31vnc -passwd <password> [-rfbport <port>] [-poll <milliseconds>]
 *           [other LibVNCServer options]
 *   nt31vnc -stop      stops the server that runs on this system
 *
 * Limits: the pointer shape of the system is not sent, Ctrl+Alt+Del cannot
 * be sent, and the VNC authentication protects only the password (not the
 * session data). Use the server on a trusted network only.
 *
 */

#include <rfb/rfb.h>
#include <rfb/keysym.h>

#include <windows.h>

enum { BYTES_PER_PIXEL = 4, BAND_ROWS = 16, BLOCK_PIXELS = 64 };

static const char stop_event_name[] = "nt31vnc_stop";

static struct {
    int width, height;
    HDC screen_dc, memory_dc;
    HBITMAP bitmap;
    HPALETTE palette;
    PALETTEENTRY palette_entries[256];
    BITMAPINFO info;
    unsigned char *shot; /* last capture, bottom row first */
} capture;

static int capture_init(void)
{
    capture.width = GetSystemMetrics(SM_CXSCREEN);
    capture.height = GetSystemMetrics(SM_CYSCREEN);
    capture.screen_dc = GetDC(NULL);
    capture.memory_dc = CreateCompatibleDC(capture.screen_dc);
    capture.bitmap = CreateCompatibleBitmap(capture.screen_dc, capture.width,
                                            capture.height);
    capture.shot = malloc((size_t)capture.width * capture.height
                          * BYTES_PER_PIXEL);

    capture.info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    capture.info.bmiHeader.biWidth = capture.width;
    capture.info.bmiHeader.biHeight = capture.height;
    capture.info.bmiHeader.biPlanes = 1;
    capture.info.bmiHeader.biBitCount = 8 * BYTES_PER_PIXEL;
    capture.info.bmiHeader.biCompression = BI_RGB;
    return capture.screen_dc != NULL && capture.memory_dc != NULL
           && capture.bitmap != NULL && capture.shot != NULL;
}

/*
 * On a display with a palette, GetDIBits translates the pixels with the
 * palette that is selected into its device context. That must be a copy of
 * the system palette, or the colors are wrong.
 */
static void update_palette(void)
{
    struct {
        WORD version, count;
        PALETTEENTRY entries[256];
    } logical;
    UINT count;

    if (!(GetDeviceCaps(capture.screen_dc, RASTERCAPS) & RC_PALETTE))
        return;
    count = GetSystemPaletteEntries(capture.screen_dc, 0, 256, logical.entries);
    if (count == 0)
        return;
    if (capture.palette != NULL
        && memcmp(logical.entries, capture.palette_entries,
                  count * sizeof(PALETTEENTRY)) == 0)
        return;

    memcpy(capture.palette_entries, logical.entries,
           count * sizeof(PALETTEENTRY));
    logical.version = 0x300;
    logical.count = (WORD)count;
    if (capture.palette != NULL) {
        SelectPalette(capture.memory_dc, GetStockObject(DEFAULT_PALETTE), FALSE);
        DeleteObject(capture.palette);
    }
    capture.palette = CreatePalette((LOGPALETTE *)&logical);
    SelectPalette(capture.memory_dc, capture.palette, FALSE);
    RealizePalette(capture.memory_dc);
}

static int capture_screen(void)
{
    HGDIOBJ previous;
    int lines;

    update_palette();
    previous = SelectObject(capture.memory_dc, capture.bitmap);
    BitBlt(capture.memory_dc, 0, 0, capture.width, capture.height,
           capture.screen_dc, 0, 0, SRCCOPY);
    /* GetDIBits needs a bitmap that is not selected into a device context. */
    SelectObject(capture.memory_dc, previous);
    lines = GetDIBits(capture.memory_dc, capture.bitmap, 0, capture.height,
                      capture.shot, &capture.info, DIB_RGB_COLORS);
    return lines == capture.height;
}

/* Copies the changed blocks to the frame buffer and reports their area. */
static void send_changes(rfbScreenInfoPtr screen)
{
    const int stride = capture.width * BYTES_PER_PIXEL;
    int band;

    for (band = 0; band < capture.height; band += BAND_ROWS) {
        int rows = capture.height - band < BAND_ROWS ? capture.height - band
                                                     : BAND_ROWS;
        int first = capture.width, last = 0;
        int x, y;

        for (x = 0; x < capture.width; x += BLOCK_PIXELS) {
            int pixels = capture.width - x < BLOCK_PIXELS ? capture.width - x
                                                          : BLOCK_PIXELS;
            int changed = 0;

            for (y = band; y < band + rows; y++) {
                unsigned char *old = (unsigned char *)screen->frameBuffer
                                     + y * stride + x * BYTES_PER_PIXEL;
                unsigned char *new = capture.shot
                                     + (capture.height - 1 - y) * stride
                                     + x * BYTES_PER_PIXEL;

                if (memcmp(old, new, pixels * BYTES_PER_PIXEL) != 0) {
                    memcpy(old, new, pixels * BYTES_PER_PIXEL);
                    changed = 1;
                }
            }
            if (changed) {
                if (x < first)
                    first = x;
                last = x + pixels;
            }
        }
        if (last > first)
            rfbMarkRectAsModified(screen, first, band, last, band + rows);
    }
}

/*
 * Windows NT 3.1 restores a minimized console window on the second click of
 * a double-click and then waits for the end of its mouse capture in a thread
 * of CSRSS that polls at a high priority; no button event ends that capture,
 * and no other thread runs. The server restores such a window itself
 * instead: Escape closes the Control menu of the first click.
 */
static int restore_console_icon(int x, int y)
{
    DWORD version = GetVersion();
    POINT point;
    HWND window;
    char name[32];

    if (LOBYTE(LOWORD(version)) != 3 || HIBYTE(LOWORD(version)) >= 50)
        return 0;
    point.x = x;
    point.y = y;
    window = WindowFromPoint(point);
    if (window == NULL || !GetClassNameA(window, name, sizeof name))
        return 0;
    if (strcmp(name, "#32772") == 0) { /* the title under an icon */
        window = GetWindow(window, GW_OWNER);
        if (window == NULL || !GetClassNameA(window, name, sizeof name))
            return 0;
    }
    if (strcmp(name, "ConsoleWindowClass") != 0 || !IsIconic(window))
        return 0;
    keybd_event(VK_ESCAPE, (BYTE)MapVirtualKey(VK_ESCAPE, 0), 0, 0);
    keybd_event(VK_ESCAPE, (BYTE)MapVirtualKey(VK_ESCAPE, 0), KEYEVENTF_KEYUP, 0);
    PostMessage(window, WM_SYSCOMMAND, SC_RESTORE, 0);
    return 1;
}

static void pointer_event(int buttons, int x, int y, rfbClientPtr client)
{
    static const struct {
        int mask;
        DWORD down, up;
    } map[] = {
        { 1, MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_LEFTUP },
        { 2, MOUSEEVENTF_MIDDLEDOWN, MOUSEEVENTF_MIDDLEUP },
        { 4, MOUSEEVENTF_RIGHTDOWN, MOUSEEVENTF_RIGHTUP },
    };
    static int pressed, skipped;
    static DWORD last_click;
    static int last_x, last_y;
    int i;

    SetCursorPos(x, y);
    if ((buttons & ~pressed) & 1) {
        DWORD now = GetTickCount();

        if (now - last_click <= GetDoubleClickTime() && abs(x - last_x) <= 4 && abs(y - last_y) <= 4
            && restore_console_icon(x, y)) {
            skipped = 1;
            last_click = now - GetDoubleClickTime() - 1;
        } else {
            last_click = now;
            last_x = x;
            last_y = y;
        }
    }
    for (i = 0; i < 3; i++)
        if ((buttons ^ pressed) & map[i].mask && !(map[i].mask == 1 && skipped))
            mouse_event(buttons & map[i].mask ? map[i].down : map[i].up,
                        0, 0, 0, 0);
    if (!(buttons & 1))
        skipped = 0;
    pressed = buttons;
    rfbDefaultPtrAddEvent(buttons, x, y, client);
}

static const struct {
    rfbKeySym keysym;
    BYTE key;
    BYTE extended;
} special_keys[] = {
    { XK_BackSpace, VK_BACK, 0 },    { XK_Tab, VK_TAB, 0 },
    { XK_Return, VK_RETURN, 0 },     { XK_Escape, VK_ESCAPE, 0 },
    { XK_Pause, VK_PAUSE, 0 },       { XK_Scroll_Lock, VK_SCROLL, 0 },
    { XK_Print, VK_SNAPSHOT, 0 },    { XK_Caps_Lock, VK_CAPITAL, 0 },
    { XK_Num_Lock, VK_NUMLOCK, 1 },  { XK_Delete, VK_DELETE, 1 },
    { XK_Insert, VK_INSERT, 1 },     { XK_Home, VK_HOME, 1 },
    { XK_End, VK_END, 1 },           { XK_Page_Up, VK_PRIOR, 1 },
    { XK_Page_Down, VK_NEXT, 1 },    { XK_Left, VK_LEFT, 1 },
    { XK_Up, VK_UP, 1 },             { XK_Right, VK_RIGHT, 1 },
    { XK_Down, VK_DOWN, 1 },         { XK_Shift_L, VK_SHIFT, 0 },
    { XK_Shift_R, VK_SHIFT, 0 },     { XK_Control_L, VK_CONTROL, 0 },
    { XK_Control_R, VK_CONTROL, 1 }, { XK_Alt_L, VK_MENU, 0 },
    { XK_Alt_R, VK_MENU, 1 },        { XK_Meta_L, VK_MENU, 0 },
    { XK_Meta_R, VK_MENU, 1 },       { XK_KP_Enter, VK_RETURN, 1 },
    { XK_KP_Add, VK_ADD, 0 },        { XK_KP_Subtract, VK_SUBTRACT, 0 },
    { XK_KP_Multiply, VK_MULTIPLY, 0 }, { XK_KP_Divide, VK_DIVIDE, 1 },
    { XK_KP_Decimal, VK_DECIMAL, 0 },
};

static void send_key(BYTE key, int extended, int down)
{
    DWORD flags = (extended ? KEYEVENTF_EXTENDEDKEY : 0)
                  | (down ? 0 : KEYEVENTF_KEYUP);

    keybd_event(key, (BYTE)MapVirtualKey(key, 0), flags, 0);
}

/*
 * A character key. The viewer sends the character, not the key: the shift
 * state that makes this character on the keyboard layout of this system can
 * be different from the state of the viewer's modifier keys.
 */
static void character_key(rfbKeySym keysym, int down)
{
    enum { SHIFT = 1, CONTROL = 2, ALT = 4 };
    static BYTE key_of_character[256];
    SHORT scan;
    int wanted, shift, control, alt;

    if (!down) {
        if (key_of_character[keysym] != 0)
            send_key(key_of_character[keysym], 0, 0);
        key_of_character[keysym] = 0;
        return;
    }
    scan = VkKeyScan((char)keysym);
    if (scan == -1)
        return;
    wanted = (scan >> 8) & (SHIFT | CONTROL | ALT);
    shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
    control = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
    alt = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
    key_of_character[keysym] = (BYTE)scan;

    /* A key combination such as Ctrl+C: do not change the modifiers. */
    if (control || alt) {
        send_key((BYTE)scan, 0, 1);
        return;
    }
    if (((wanted & SHIFT) != 0) != shift)
        send_key(VK_SHIFT, 0, !shift);
    if (wanted & CONTROL)
        send_key(VK_CONTROL, 0, 1);
    if (wanted & ALT)
        send_key(VK_MENU, 0, 1);
    send_key((BYTE)scan, 0, 1);
    if (wanted & ALT)
        send_key(VK_MENU, 0, 0);
    if (wanted & CONTROL)
        send_key(VK_CONTROL, 0, 0);
    if (((wanted & SHIFT) != 0) != shift)
        send_key(VK_SHIFT, 0, shift);
}

static void keyboard_event(rfbBool down, rfbKeySym keysym, rfbClientPtr client)
{
    size_t i;

    (void)client;
    if (keysym >= 0x20 && keysym <= 0xff) {
        character_key(keysym, down);
        return;
    }
    if (keysym >= XK_F1 && keysym <= XK_F12) {
        send_key((BYTE)(VK_F1 + (keysym - XK_F1)), 0, down);
        return;
    }
    if (keysym >= XK_KP_0 && keysym <= XK_KP_9) {
        send_key((BYTE)(VK_NUMPAD0 + (keysym - XK_KP_0)), 0, down);
        return;
    }
    for (i = 0; i < sizeof(special_keys) / sizeof(special_keys[0]); i++) {
        if (special_keys[i].keysym == keysym) {
            send_key(special_keys[i].key, special_keys[i].extended, down);
            return;
        }
    }
}

/* Removes "-poll <milliseconds>" from the arguments and returns the value. */
static DWORD poll_argument(int *argc, char **argv)
{
    DWORD interval = 200;
    int i;

    for (i = 1; i + 1 < *argc; i++) {
        if (strcmp(argv[i], "-poll") == 0) {
            interval = (DWORD)atoi(argv[i + 1]);
            memmove(&argv[i], &argv[i + 2], (*argc - i - 2) * sizeof(argv[0]));
            *argc -= 2;
            break;
        }
    }
    return interval;
}

int main(int argc, char **argv)
{
    DWORD interval = poll_argument(&argc, argv);
    DWORD last_capture = 0;
    rfbScreenInfoPtr screen;
    HANDLE stop;

    if (argc == 2 && strcmp(argv[1], "-stop") == 0) {
        stop = OpenEvent(EVENT_MODIFY_STATE, FALSE, stop_event_name);
        if (stop == NULL) {
            fprintf(stderr, "nt31vnc: no server runs\n");
            return 1;
        }
        SetEvent(stop);
        return 0;
    }
    stop = CreateEvent(NULL, TRUE, FALSE, stop_event_name);
    if (!capture_init()) {
        fprintf(stderr, "nt31vnc: cannot read the screen\n");
        return 1;
    }
    screen = rfbGetScreen(&argc, argv, capture.width, capture.height, 8, 3,
                          BYTES_PER_PIXEL);
    if (screen == NULL)
        return 1;
    if (screen->authPasswdData == NULL) {
        fprintf(stderr, "nt31vnc: a password is necessary: -passwd <password>\n");
        return 1;
    }

    /* The byte sequence of a 32-bit DIB is blue, green, red. */
    screen->serverFormat.redShift = 16;
    screen->serverFormat.greenShift = 8;
    screen->serverFormat.blueShift = 0;
    screen->desktopName = "Windows NT";
    screen->frameBuffer = calloc((size_t)capture.width * capture.height,
                                 BYTES_PER_PIXEL);
    screen->ptrAddEvent = pointer_event;
    screen->kbdAddEvent = keyboard_event;
    screen->alwaysShared = TRUE;
    if (screen->frameBuffer == NULL)
        return 1;

    rfbInitServer(screen);
    if (screen->listenSock == RFB_INVALID_SOCKET) {
        fprintf(stderr, "nt31vnc: cannot listen on port %d\n", screen->port);
        return 1;
    }
    printf("nt31vnc: %dx%d, port %d\n", capture.width, capture.height,
           screen->port);
    fflush(stdout);

    if (capture_screen())
        send_changes(screen);
    while (rfbIsActive(screen)
           && WaitForSingleObject(stop, 0) != WAIT_OBJECT_0) {
        rfbProcessEvents(screen, 20000);
        if (screen->clientHead != NULL
            && GetTickCount() - last_capture >= interval) {
            if (capture_screen())
                send_changes(screen);
            last_capture = GetTickCount();
        }
    }
    rfbShutdownServer(screen, TRUE);
    return 0;
}
