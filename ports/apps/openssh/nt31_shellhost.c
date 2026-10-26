/*
 * ssh-shellhost.exe for Windows NT 3.x: the pseudo terminal of sshd.
 *
 * The program of OpenSSH (contrib/win32/win32compat/shell-host.c) gets the
 * changes of a console from window events, which this system does not
 * have. This program reads the console again and again instead:
 *
 *   ssh-shellhost.exe ---pty <command line>
 *       standard input:  keys of the client, as a terminal sends them
 *       standard output: the console window as terminal sequences (UTF-8)
 *       standard error:  control channel of sshd (window size of the client)
 *   ssh-shellhost.exe -c "<command line>"
 *       runs the command line with the standard handles of this program
 *
 * The command runs in the console of this program (sshd starts it with a
 * hidden one). The console has a screen buffer of BUFFER_ROWS rows, as a
 * command prompt window with a scroll bar. The client shows the window of
 * that buffer; each row that leaves the window at the top goes into the
 * scroll-back store of the client terminal.
 *
 */

#include <windows.h>

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_ROWS 2000
#define READ_CELLS 6000
#define PTY_SIGNAL_RESIZE_WINDOW 8
#define DEFAULT_ATTRIBUTES (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)
#define BUSY_INTERVAL 15
#define IDLE_INTERVAL 100
#define BUSY_TIME 1000

static HANDLE console_in, console_out, pipe_in, pipe_out, pipe_control, child, wake;
/* The screen buffer that the console shows now. A program can make its own
   buffer and show it (a debugger or an editor, for example). */
static HANDLE screen;

/* --- output to the client --- */

static char *out;
static size_t out_used, out_size;

static void put(const char *text, size_t length)
{
	if (out_used + length > out_size) {
		out_size = (out_used + length) * 2;
		out = realloc(out, out_size);
		if (out == NULL)
			ExitProcess(255);
	}
	memcpy(out + out_used, text, length);
	out_used += length;
}

static void putf(const char *format, ...)
{
	char text[64];
	va_list arguments;

	va_start(arguments, format);
	put(text, vsprintf(text, format, arguments));
	va_end(arguments);
}

static void put_character(WCHAR character)
{
	char utf8[3];

	if (character < 0x20 || character == 0x7F)
		character = L' ';
	if (character < 0x80) {
		utf8[0] = (char)character;
		put(utf8, 1);
	} else if (character < 0x800) {
		utf8[0] = (char)(0xC0 | (character >> 6));
		utf8[1] = (char)(0x80 | (character & 0x3F));
		put(utf8, 2);
	} else {
		utf8[0] = (char)(0xE0 | (character >> 12));
		utf8[1] = (char)(0x80 | ((character >> 6) & 0x3F));
		utf8[2] = (char)(0x80 | (character & 0x3F));
		put(utf8, 3);
	}
}

/* Ends the command and this program: sshd closed the session. */
static void end_session(void)
{
	TerminateProcess(child, 255);
	ExitProcess(255);
}

static void flush(void)
{
	size_t sent = 0;
	DWORD written;

	while (sent < out_used) {
		if (!WriteFile(pipe_out, out + sent, (DWORD)(out_used - sent), &written, NULL))
			end_session();
		sent += written;
	}
	out_used = 0;
}

/* --- the window of the console, as the client shows it --- */

static HANDLE open_console(const WCHAR *name);

static CHAR_INFO *shadow;
static int rows, columns, top;
static int pen = -1;
static int shown_cursor_x = -1, shown_cursor_y = -1, shown_cursor_visible = 1;
static volatile LONG wanted_columns, wanted_rows;

static int ansi_colour(int colour)
{
	return ((colour & 4) >> 2) | (colour & 2) | ((colour & 1) << 2);
}

static void set_pen(WORD attributes)
{
	int foreground = attributes & 7, background = (attributes >> 4) & 7;

	attributes &= 0xFF;
	if (pen == attributes)
		return;
	pen = attributes;
	put("\x1b[0", 3);
	if (attributes & FOREGROUND_INTENSITY)
		putf(";%d", 90 + ansi_colour(foreground));
	else if (foreground != 7)
		putf(";%d", 30 + ansi_colour(foreground));
	if (attributes & BACKGROUND_INTENSITY)
		putf(";%d", 100 + ansi_colour(background));
	else if (background != 0)
		putf(";%d", 40 + ansi_colour(background));
	put("m", 1);
}

static void blank(CHAR_INFO *cells, int count)
{
	while (count-- > 0) {
		cells->Char.UnicodeChar = L' ';
		cells->Attributes = DEFAULT_ATTRIBUTES;
		cells++;
	}
}

static int same_cell(const CHAR_INFO *one, const CHAR_INFO *other)
{
	return one->Char.UnicodeChar == other->Char.UnicodeChar &&
	    (one->Attributes & 0xFF) == (other->Attributes & 0xFF);
}

static int is_default_blank(const CHAR_INFO *cell)
{
	return (cell->Char.UnicodeChar == L' ' || cell->Char.UnicodeChar == 0) &&
	    ((cell->Attributes >> 4) & 0xF) == 0;
}

/* Sends the cells of a row that are not as the client shows them. */
static void paint_row(int row, const CHAR_INFO *line)
{
	CHAR_INFO *shown = shadow + row * columns;
	int first = 0, last = columns - 1, end = columns, column;

	while (first < columns && same_cell(shown + first, line + first))
		first++;
	if (first == columns)
		return;
	while (same_cell(shown + last, line + last))
		last--;
	while (end > 0 && is_default_blank(line + end - 1))
		end--;
	putf("\x1b[%d;%dH", row + 1, first + 1);
	for (column = first; column <= last && column < end; column++) {
		set_pen(line[column].Attributes);
		put_character(line[column].Char.UnicodeChar);
	}
	if (last >= end) {
		set_pen(DEFAULT_ATTRIBUTES);
		put("\x1b[K", 3);
	}
	memcpy(shown, line, columns * sizeof(CHAR_INFO));
	shown_cursor_x = -1;
}

/* Moves the rows of the client up by one and sends the new last row. */
static void scroll_row(const CHAR_INFO *line)
{
	set_pen(DEFAULT_ATTRIBUTES);
	putf("\x1b[%d;1H\n", rows);
	memmove(shadow, shadow + columns, (rows - 1) * columns * sizeof(CHAR_INFO));
	blank(shadow + (rows - 1) * columns, columns);
	paint_row(rows - 1, line);
	shown_cursor_x = -1;
}

/* Cells that look the same get the same value. */
static void normalize(CHAR_INFO *cells, int count)
{
	for (; count > 0; count--, cells++) {
		if (cells->Char.UnicodeChar == 0)
			cells->Char.UnicodeChar = L' ';
		if (is_default_blank(cells))
			cells->Attributes = DEFAULT_ATTRIBUTES;
	}
}

static void read_rows(int left, int first, int count, CHAR_INFO *cells)
{
	int step = READ_CELLS / columns;

	if (step < 1)
		step = 1;
	while (count > 0) {
		SMALL_RECT area;
		COORD size, origin = { 0, 0 };
		int part = count < step ? count : step;

		area.Left = (SHORT)left;
		area.Right = (SHORT)(left + columns - 1);
		area.Top = (SHORT)first;
		area.Bottom = (SHORT)(first + part - 1);
		size.X = (SHORT)columns;
		size.Y = (SHORT)part;
		if (!ReadConsoleOutputW(screen, cells, size, origin, &area))
			blank(cells, part * columns);
		normalize(cells, part * columns);
		cells += part * columns;
		first += part;
		count -= part;
	}
}

static void set_view(int new_columns, int new_rows, int new_top)
{
	free(shadow);
	columns = new_columns;
	rows = new_rows;
	top = new_top;
	shadow = malloc(rows * columns * sizeof(CHAR_INFO));
	if (shadow == NULL)
		ExitProcess(255);
	blank(shadow, rows * columns);
	set_pen(DEFAULT_ATTRIBUTES);
	put("\x1b[H\x1b[2J", 7);
	shown_cursor_x = -1;
}

/* Gives the console window the size of the client terminal. */
static void resize_console(int new_columns, int new_rows)
{
	CONSOLE_SCREEN_BUFFER_INFO info;
	COORD largest = GetLargestConsoleWindowSize(screen), size;
	SMALL_RECT window;
	int first;

	if (!GetConsoleScreenBufferInfo(screen, &info))
		return;
	if (largest.X > 0 && new_columns > largest.X)
		new_columns = largest.X;
	if (largest.Y > 0 && new_rows > largest.Y)
		new_rows = largest.Y;
	if (new_columns < 2 || new_rows < 2)
		return;
	first = info.srWindow.Top;
	if (info.dwCursorPosition.Y > first + new_rows - 1)
		first = info.dwCursorPosition.Y - new_rows + 1;
	if (first + new_rows > BUFFER_ROWS)
		first = BUFFER_ROWS - new_rows;
	window.Left = 0;
	window.Right = (SHORT)(new_columns - 1);
	window.Top = (SHORT)first;
	window.Bottom = (SHORT)(first + new_rows - 1);
	size.X = (SHORT)new_columns;
	size.Y = BUFFER_ROWS;
	/* The window must be in the buffer at each step. */
	if (new_columns <= info.dwSize.X && info.dwSize.Y >= BUFFER_ROWS) {
		SetConsoleWindowInfo(screen, TRUE, &window);
		SetConsoleScreenBufferSize(screen, size);
	} else {
		SMALL_RECT smallest = { 0, 0, 1, 1 };

		SetConsoleWindowInfo(screen, TRUE, &smallest);
		SetConsoleScreenBufferSize(screen, size);
		SetConsoleWindowInfo(screen, TRUE, &window);
	}
}

/*
 * The console moved all rows up because its buffer was full. Returns 1 if
 * the rows of the client were moved the same way.
 */
static int follow_full_buffer(const CHAR_INFO *view)
{
	int moved, row;

	if (memcmp(view, shadow, rows * columns * sizeof(CHAR_INFO)) == 0)
		return 0;
	for (moved = 1; moved < rows; moved++) {
		if (memcmp(view, shadow + moved * columns,
		    (rows - moved) * columns * sizeof(CHAR_INFO)) == 0) {
			for (row = rows - moved; row < rows; row++)
				scroll_row(view + row * columns);
			return 1;
		}
	}
	return 0;
}

/* Sends what changed in a screen buffer. Returns 1 if something did. */
static int update_screen(LONG new_columns)
{
	CONSOLE_SCREEN_BUFFER_INFO info;
	CONSOLE_CURSOR_INFO cursor;
	CHAR_INFO *cells;
	int window_columns, window_rows, moved, row, x, y, visible;

	if (new_columns != 0)
		resize_console(new_columns, wanted_rows);
	if (!GetConsoleScreenBufferInfo(screen, &info))
		return 0;
	window_columns = info.srWindow.Right - info.srWindow.Left + 1;
	window_rows = info.srWindow.Bottom - info.srWindow.Top + 1;
	if (info.dwCursorPosition.Y > info.srWindow.Bottom) {
		info.srWindow.Top = (SHORT)(info.dwCursorPosition.Y - window_rows + 1);
		info.srWindow.Bottom = info.dwCursorPosition.Y;
		SetConsoleWindowInfo(screen, TRUE, &info.srWindow);
	}
	if (window_columns != columns || window_rows != rows || info.srWindow.Top < top)
		set_view(window_columns, window_rows, info.srWindow.Top);

	/* The rows between the old and the new window are sent too: the
	   client has all output in its scroll-back store. */
	moved = info.srWindow.Top - top;
	cells = malloc((rows + moved) * columns * sizeof(CHAR_INFO));
	if (cells == NULL)
		return 0;
	read_rows(info.srWindow.Left, top, rows + moved, cells);
	if (moved == 0 && info.srWindow.Bottom == info.dwSize.Y - 1)
		follow_full_buffer(cells);
	for (row = 0; row < rows; row++)
		paint_row(row, cells + row * columns);
	for (row = rows; row < rows + moved; row++)
		scroll_row(cells + row * columns);
	free(cells);
	top = info.srWindow.Top;

	x = info.dwCursorPosition.X - info.srWindow.Left;
	y = info.dwCursorPosition.Y - top;
	visible = !GetConsoleCursorInfo(screen, &cursor) || cursor.bVisible;
	if (x < 0 || x >= columns || y < 0 || y >= rows)
		visible = 0;
	if (visible && (x != shown_cursor_x || y != shown_cursor_y)) {
		putf("\x1b[%d;%dH", y + 1, x + 1);
		shown_cursor_x = x;
		shown_cursor_y = y;
	}
	if (visible != shown_cursor_visible) {
		put(visible ? "\x1b[?25h" : "\x1b[?25l", 6);
		shown_cursor_visible = visible;
	}
	if (out_used == 0)
		return 0;
	flush();
	return 1;
}

/* Sends what changed in the console. Returns 1 if something did. */
static int update(void)
{
	LONG new_columns = InterlockedExchange((LONG *)&wanted_columns, 0);
	HANDLE active = open_console(L"CONOUT$");
	int changed;

	screen = active != INVALID_HANDLE_VALUE ? active : console_out;
	changed = update_screen(new_columns);
	screen = console_out;
	if (active != INVALID_HANDLE_VALUE)
		CloseHandle(active);
	return changed;
}

/* --- keys of the client --- */

static void send_key(WORD virtual_key, WCHAR character, DWORD state)
{
	INPUT_RECORD records[2];
	DWORD written;

	memset(records, 0, sizeof(records));
	records[0].EventType = KEY_EVENT;
	records[0].Event.KeyEvent.bKeyDown = TRUE;
	records[0].Event.KeyEvent.wRepeatCount = 1;
	records[0].Event.KeyEvent.wVirtualKeyCode = virtual_key;
	records[0].Event.KeyEvent.wVirtualScanCode = (WORD)MapVirtualKeyW(virtual_key, 0);
	records[0].Event.KeyEvent.uChar.UnicodeChar = character;
	records[0].Event.KeyEvent.dwControlKeyState = state;
	records[1] = records[0];
	records[1].Event.KeyEvent.bKeyDown = FALSE;
	WriteConsoleInputW(console_in, records, 2, &written);
}

static void send_character(WCHAR character, DWORD state)
{
	DWORD mode = 0;
	SHORT scan;

	switch (character) {
	case 3:
		if (GetConsoleMode(console_in, &mode) && (mode & ENABLE_PROCESSED_INPUT)) {
			GenerateConsoleCtrlEvent(CTRL_C_EVENT, 0);
			return;
		}
		break;
	case L'\r':
		send_key(VK_RETURN, L'\r', state);
		return;
	case L'\t':
		send_key(VK_TAB, L'\t', state);
		return;
	case 8:
	case 0x7F:
		send_key(VK_BACK, 8, state);
		return;
	case 0x1B:
		send_key(VK_ESCAPE, 0x1B, state);
		return;
	}
	if (character >= 1 && character <= 26) {
		send_key((WORD)(L'A' + character - 1), character, state | LEFT_CTRL_PRESSED);
		return;
	}
	scan = VkKeyScanW(character);
	if (scan == -1)
		send_key(0, character, state);
	else
		send_key((WORD)(scan & 0xFF), character, state | ((scan & 0x100) ? SHIFT_PRESSED : 0));
}

static DWORD modifier_state(int parameter)
{
	DWORD state = 0;

	if (parameter < 2)
		return 0;
	parameter--;
	if (parameter & 1)
		state |= SHIFT_PRESSED;
	if (parameter & 2)
		state |= LEFT_ALT_PRESSED;
	if (parameter & 4)
		state |= LEFT_CTRL_PRESSED;
	return state;
}

static WORD key_of_number(int number)
{
	static const WORD function_keys[] = { VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, 0, VK_F6, VK_F7,
		VK_F8, VK_F9, VK_F10, 0, VK_F11, VK_F12 };

	switch (number) {
	case 1: case 7: return VK_HOME;
	case 2: return VK_INSERT;
	case 3: return VK_DELETE;
	case 4: case 8: return VK_END;
	case 5: return VK_PRIOR;
	case 6: return VK_NEXT;
	}
	if (number >= 11 && number <= 24)
		return function_keys[number - 11];
	return 0;
}

static WORD key_of_letter(char letter)
{
	switch (letter) {
	case 'A': return VK_UP;
	case 'B': return VK_DOWN;
	case 'C': return VK_RIGHT;
	case 'D': return VK_LEFT;
	case 'H': return VK_HOME;
	case 'F': return VK_END;
	case 'P': return VK_F1;
	case 'Q': return VK_F2;
	case 'R': return VK_F3;
	case 'S': return VK_F4;
	}
	return 0;
}

/*
 * Takes one key from the bytes of the client. Returns the number of bytes
 * of the key, or 0 if the bytes are the start of a longer sequence.
 */
static int take_key(const unsigned char *bytes, int count)
{
	int length = 1, parameters[2] = { 0, 0 }, index = 0, position;
	WCHAR character;

	if (bytes[0] == 0x1B) {
		if (count < 2)
			return 0;
		if (bytes[1] == '[' || bytes[1] == 'O') {
			WORD key;

			for (position = 2; position < count; position++) {
				unsigned char byte = bytes[position];

				if (byte >= '0' && byte <= '9')
					parameters[index] = parameters[index] * 10 + (byte - '0');
				else if (byte == ';' && index == 0)
					index = 1;
				else
					break;
			}
			if (position == count)
				return count < 16 ? 0 : count;
			if (bytes[position] == '~')
				key = key_of_number(parameters[0]);
			else if (bytes[position] == 'Z')
				key = VK_TAB, parameters[1] = 2;
			else
				key = key_of_letter((char)bytes[position]);
			if (key == VK_TAB)
				send_key(key, L'\t', modifier_state(parameters[1]));
			else if (key != 0)
				send_key(key, 0, modifier_state(parameters[1]) |
				    (key >= VK_F1 && key <= VK_F12 ? 0 : ENHANCED_KEY));
			return position + 1;
		}
		length = take_key(bytes + 1, count - 1);
		return length == 0 ? 0 : length + 1;
	}
	if (bytes[0] >= 0xF0)
		length = 4;
	else if (bytes[0] >= 0xE0)
		length = 3;
	else if (bytes[0] >= 0xC0)
		length = 2;
	if (count < length)
		return 0;
	if (length == 1)
		character = bytes[0];
	else if (length == 2)
		character = (WCHAR)(((bytes[0] & 0x1F) << 6) | (bytes[1] & 0x3F));
	else if (length == 3)
		character = (WCHAR)(((bytes[0] & 0x0F) << 12) | ((bytes[1] & 0x3F) << 6) | (bytes[2] & 0x3F));
	else
		character = L'?';
	send_character(character, 0);
	return length;
}

/* An Escape key alone and a key with Alt both start with the byte 1B. */
static void take_escape(const unsigned char *bytes, int count)
{
	int position, length;

	send_key(VK_ESCAPE, 0x1B, 0);
	for (position = 1; position < count; position += length) {
		length = take_key(bytes + position, count - position);
		if (length == 0)
			break;
	}
}

static DWORD WINAPI input_thread(LPVOID unused)
{
	unsigned char bytes[1024];
	DWORD received, waiting;
	int count = 0, position, length, tries;

	for (;;) {
		if (!ReadFile(pipe_in, bytes + count, sizeof(bytes) - count, &received, NULL) || received == 0)
			break;
		count += received;
		for (;;) {
			for (position = 0; position < count; position += length) {
				length = take_key(bytes + position, count - position);
				if (length == 0)
					break;
			}
			count -= position;
			memmove(bytes, bytes + position, count);
			if (count == 0)
				break;
			/* The rest of a sequence comes at once; a key alone does not. */
			for (tries = 0, waiting = 0; tries < 5 && waiting == 0; tries++) {
				Sleep(10);
				PeekNamedPipe(pipe_in, NULL, 0, NULL, &waiting, NULL);
			}
			if (waiting == 0) {
				if (bytes[0] == 0x1B)
					take_escape(bytes, count);
				count = 0;
				break;
			}
			if (!ReadFile(pipe_in, bytes + count, sizeof(bytes) - count, &received, NULL) || received == 0)
				break;
			count += received;
		}
		SetEvent(wake);
	}
	return 0;
}

static DWORD WINAPI control_thread(LPVOID unused)
{
	unsigned short packet[3];
	DWORD received;

	while (ReadFile(pipe_control, packet, sizeof(packet), &received, NULL) && received == sizeof(packet)) {
		if (packet[0] != PTY_SIGNAL_RESIZE_WINDOW)
			break;
		wanted_rows = packet[2];
		wanted_columns = packet[1];
		SetEvent(wake);
	}
	end_session();
	return 0;
}

/* --- start --- */

static BOOL WINAPI ignore_control_event(DWORD event)
{
	return event == CTRL_C_EVENT || event == CTRL_BREAK_EVENT;
}

static HANDLE open_console(const WCHAR *name)
{
	SECURITY_ATTRIBUTES inherit = { sizeof(inherit), NULL, TRUE };

	return CreateFileW(name, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit,
	    OPEN_EXISTING, 0, NULL);
}

/* The command must not get the pipes: a program that it leaves behind
   would keep the session open. */
static HANDLE private_handle(DWORD standard)
{
	HANDLE handle = GetStdHandle(standard), copy = NULL;

	if (!DuplicateHandle(GetCurrentProcess(), handle, GetCurrentProcess(), &copy, 0, FALSE,
	    DUPLICATE_SAME_ACCESS))
		return handle;
	CloseHandle(handle);
	return copy;
}

static int run_with_pty(WCHAR *command)
{
	STARTUPINFOW own, startup;
	PROCESS_INFORMATION process;
	HANDLE waits[2];
	DWORD id, code = 255, busy_until = 0;

	GetStartupInfoW(&own);
	pipe_in = private_handle(STD_INPUT_HANDLE);
	pipe_out = private_handle(STD_OUTPUT_HANDLE);
	pipe_control = private_handle(STD_ERROR_HANDLE);

	console_in = open_console(L"CONIN$");
	if (console_in == INVALID_HANDLE_VALUE) {
		AllocConsole();
		console_in = open_console(L"CONIN$");
	}
	console_out = open_console(L"CONOUT$");
	if (console_in == INVALID_HANDLE_VALUE || console_out == INVALID_HANDLE_VALUE) {
		static const char message[] = "ssh-shellhost: no console\r\n";
		DWORD written;

		WriteFile(pipe_out, message, sizeof(message) - 1, &written, NULL);
		return 255;
	}
	SetConsoleCtrlHandler(NULL, FALSE);
	SetConsoleCtrlHandler(ignore_control_event, TRUE);
	if (!(own.dwFlags & STARTF_USECOUNTCHARS) || own.dwXCountChars == 0 || own.dwYCountChars == 0) {
		own.dwXCountChars = 80;
		own.dwYCountChars = 25;
	}
	resize_console(own.dwXCountChars, own.dwYCountChars);
	wake = CreateEventA(NULL, FALSE, FALSE, NULL);

	memset(&startup, 0, sizeof(startup));
	startup.cb = sizeof(startup);
	startup.dwFlags = STARTF_USESTDHANDLES;
	startup.hStdInput = console_in;
	startup.hStdOutput = console_out;
	startup.hStdError = console_out;
	if (!CreateProcessW(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &process)) {
		putf("ssh-shellhost: cannot run the command, error %lu\r\n", GetLastError());
		flush();
		return 255;
	}
	CloseHandle(process.hThread);
	child = process.hProcess;
	CloseHandle(CreateThread(NULL, 0, input_thread, NULL, 0, &id));
	CloseHandle(CreateThread(NULL, 0, control_thread, NULL, 0, &id));

	waits[0] = child;
	waits[1] = wake;
	for (;;) {
		DWORD now = GetTickCount();
		DWORD result = WaitForMultipleObjects(2, waits, FALSE,
		    (LONG)(busy_until - now) > 0 ? BUSY_INTERVAL : IDLE_INTERVAL);

		if (update() || result == WAIT_OBJECT_0 + 1)
			busy_until = GetTickCount() + BUSY_TIME;
		if (result == WAIT_OBJECT_0)
			break;
	}
	update();
	set_pen(DEFAULT_ATTRIBUTES);
	put("\x1b[?25h\r\n", 8);
	flush();
	GetExitCodeProcess(child, &code);
	return (int)code;
}

static int run_as_shell(WCHAR *command)
{
	STARTUPINFOW startup;
	PROCESS_INFORMATION process;
	DWORD code = 255;
	size_t length = wcslen(command);

	if (length > 2 && command[0] == L'"' && command[length - 1] == L'"') {
		command[length - 1] = 0;
		command++;
	}
	memset(&startup, 0, sizeof(startup));
	startup.cb = sizeof(startup);
	if (!CreateProcessW(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &process)) {
		printf("ssh-shellhost cannot run the command, error %lu\n", GetLastError());
		return 255;
	}
	CloseHandle(process.hThread);
	CloseHandle(GetStdHandle(STD_INPUT_HANDLE));
	CloseHandle(GetStdHandle(STD_OUTPUT_HANDLE));
	CloseHandle(GetStdHandle(STD_ERROR_HANDLE));
	WaitForSingleObject(process.hProcess, INFINITE);
	GetExitCodeProcess(process.hProcess, &code);
	return (int)code;
}

int main(void)
{
	WCHAR *line = _wcsdup(GetCommandLineW()), *option;

	if (line != NULL && (option = wcsstr(line, L" ---pty ")) != NULL) {
		for (option += 8; *option == L' '; option++)
			;
		if (*option != 0)
			return run_with_pty(option);
	} else if (line != NULL && (option = wcsstr(line, L" -c ")) != NULL) {
		for (option += 4; *option == L' '; option++)
			;
		if (*option != 0)
			return run_as_shell(option);
	}
	printf("usage: ssh-shellhost ---pty <command line> | -c \"<command line>\"\n");
	return 255;
}
