/* Glyph index functions of GDI for ported programs on Windows NT 3.x.

   Windows NT 3.51 has the functions that take characters (ExtTextOut,
   GetGlyphOutline, GetCharWidth32), and GetFontData. It does not have the
   forms that take glyph indices (ETO_GLYPH_INDEX, GGO_GLYPH_INDEX,
   GetGlyphIndices, GetCharWidthI), which the font code of the platform
   uses. The functions here read the character map of the font ('cmap',
   format 4) and change a glyph index back to a character for the system
   function. A glyph that no character maps to cannot be drawn.

   On Windows NT 4.0 and later the functions of the system are used. */
#include <windows.h>
#include "nt31_winapi_lookup.h"
#include <stdlib.h>
#include <string.h>

#define TAG(a, b, c, d) ((DWORD)(a) | ((DWORD)(b) << 8) | ((DWORD)(c) << 16) | ((DWORD)(d) << 24))
#define NO_GLYPH 0xFFFF
#define MAX_FACES 24

#undef ExtTextOutW
#undef GetGlyphOutlineW

struct face {
    LOGFONTW font;
    WORD *glyph_of_char; /* 65536 entries, 0 for no glyph */
    WCHAR *char_of_glyph; /* glyph_count entries, 0 for no character */
    UINT glyph_count;
    DWORD used;
};

static struct face faces[MAX_FACES];
static DWORD use_counter;
static LONG lock;

static void enter(void) {
    while (InterlockedExchange(&lock, 1) != 0)
        Sleep(0);
}

static void leave(void) { InterlockedExchange(&lock, 0); }

static int old_system(void) { return LOBYTE(LOWORD(GetVersion())) < 4; }

static FARPROC system_function(const char *name) { return nt31_winapi_lookup("gdi32.dll", name, 0); }

static WORD be16(const BYTE *p) { return (WORD)((p[0] << 8) | p[1]); }
static DWORD be32(const BYTE *p) { return ((DWORD)be16(p) << 16) | be16(p + 2); }

/* Fills the tables of a face from a format 4 subtable. */
static void read_format4(struct face *face, const BYTE *table, DWORD size) {
    DWORD segments, i;
    const BYTE *ends, *starts, *deltas, *offsets;

    if (size < 16 || be16(table) != 4)
        return;
    segments = be16(table + 6) / 2;
    if (16 + segments * 8 > size)
        return;
    ends = table + 14;
    starts = ends + segments * 2 + 2;
    deltas = starts + segments * 2;
    offsets = deltas + segments * 2;
    for (i = 0; i < segments; ++i) {
        DWORD start = be16(starts + i * 2), end = be16(ends + i * 2), c;
        WORD delta = be16(deltas + i * 2), offset = be16(offsets + i * 2);
        if (start > end || start == 0xFFFF)
            continue;
        for (c = start; c <= end && c < 0xFFFF; ++c) {
            WORD glyph;
            if (offset == 0) {
                glyph = (WORD)(c + delta);
            } else {
                const BYTE *entry = offsets + i * 2 + offset + (c - start) * 2;
                if (entry + 2 > table + size)
                    break;
                glyph = be16(entry);
                if (glyph != 0)
                    glyph = (WORD)(glyph + delta);
            }
            if (glyph == 0)
                continue;
            face->glyph_of_char[c] = glyph;
            if (glyph < face->glyph_count && face->char_of_glyph[glyph] == 0)
                face->char_of_glyph[glyph] = (WCHAR)c;
        }
    }
}

static void load_face(struct face *face, HDC dc) {
    BYTE head[6], *cmap;
    DWORD size, tables, i, best = 0, best_rank = 0;

    face->glyph_count = 0;
    if (GetFontData(dc, TAG('m', 'a', 'x', 'p'), 4, head, 2) == 2)
        face->glyph_count = be16(head);
    size = GetFontData(dc, TAG('c', 'm', 'a', 'p'), 0, NULL, 0);
    if (face->glyph_count == 0 || size == GDI_ERROR || size < 4)
        return;
    cmap = malloc(size);
    face->glyph_of_char = calloc(65536, sizeof(WORD));
    face->char_of_glyph = calloc(face->glyph_count, sizeof(WCHAR));
    if (cmap == NULL || face->glyph_of_char == NULL || face->char_of_glyph == NULL ||
        GetFontData(dc, TAG('c', 'm', 'a', 'p'), 0, cmap, size) != size) {
        free(cmap);
        free(face->glyph_of_char);
        free(face->char_of_glyph);
        face->glyph_of_char = NULL;
        face->char_of_glyph = NULL;
        return;
    }
    /* The Unicode table of Windows first, then the symbol table. */
    tables = be16(cmap + 2);
    for (i = 0; i < tables && 4 + (i + 1) * 8 <= size; ++i) {
        const BYTE *record = cmap + 4 + i * 8;
        WORD platform = be16(record), encoding = be16(record + 2);
        DWORD rank = platform == 3 && encoding == 1 ? 3 : platform == 3 && encoding == 0 ? 2 : platform == 0 ? 1 : 0;
        DWORD offset = be32(record + 4);
        if (rank > best_rank && offset + 16 <= size && be16(cmap + offset) == 4) {
            best_rank = rank;
            best = offset;
        }
    }
    if (best_rank != 0) {
        DWORD length = be16(cmap + best + 2);
        if (best + length > size)
            length = size - best;
        read_format4(face, cmap + best, length);
    }
    free(cmap);
}

/* The face of the font that the device context has; the caller holds the
   lock. NULL for a font without a character map (a bitmap font). */
static struct face *current_face(HDC dc) {
    LOGFONTW font;
    HGDIOBJ object = GetCurrentObject(dc, OBJ_FONT);
    struct face *face = NULL, *oldest = &faces[0];
    int i;

    memset(&font, 0, sizeof(font));
    if (object == NULL || GetObjectW(object, sizeof(font), &font) == 0)
        return NULL;
    /* The size has no effect on the character map. */
    font.lfHeight = font.lfWidth = 0;
    font.lfEscapement = font.lfOrientation = 0;
    for (i = 0; i < MAX_FACES; ++i) {
        if (faces[i].used != 0 && memcmp(&faces[i].font, &font, sizeof(font)) == 0) {
            face = &faces[i];
            break;
        }
        if (faces[i].used < oldest->used)
            oldest = &faces[i];
    }
    if (face == NULL) {
        face = oldest;
        free(face->glyph_of_char);
        free(face->char_of_glyph);
        memset(face, 0, sizeof(*face));
        face->font = font;
        load_face(face, dc);
    }
    face->used = ++use_counter;
    return face->glyph_of_char != NULL ? face : NULL;
}

/* Changes glyph indices to characters. A glyph without a character gives
   0 in the result and the return value 0. */
static int characters_of(HDC dc, const WORD *glyphs, UINT count, WCHAR *characters) {
    struct face *face;
    UINT i;
    int complete = 1;

    enter();
    face = current_face(dc);
    for (i = 0; i < count; ++i) {
        WCHAR c = face != NULL && glyphs[i] < face->glyph_count ? face->char_of_glyph[glyphs[i]] : 0;
        if (c == 0)
            complete = 0;
        characters[i] = c;
    }
    leave();
    return complete;
}

DWORD WINAPI nt31_font_glyph_indices(HDC dc, LPCWSTR text, int count, LPWORD glyphs, DWORD flags) {
    struct face *face;
    int i;

    enter();
    face = current_face(dc);
    if (face == NULL) {
        leave();
        SetLastError(ERROR_INVALID_PARAMETER);
        return GDI_ERROR;
    }
    for (i = 0; i < count; ++i) {
        WORD glyph = face->glyph_of_char[text[i]];
        glyphs[i] = glyph != 0 ? glyph : (flags & GGI_MARK_NONEXISTING_GLYPHS) ? NO_GLYPH : 0;
    }
    leave();
    return (DWORD)count;
}

DWORD WINAPI nt31_GetGlyphOutlineW(HDC dc, UINT code, UINT format, LPGLYPHMETRICS metrics, DWORD size,
                                   LPVOID buffer, const MAT2 *matrix) {
    if (old_system()) {
        /* The system does not know the format without hints. */
        format &= ~(UINT)GGO_UNHINTED;
        if (format & GGO_GLYPH_INDEX) {
            WORD glyph = (WORD)code;
            WCHAR character;
            if (!characters_of(dc, &glyph, 1, &character)) {
                SetLastError(ERROR_INVALID_PARAMETER);
                return GDI_ERROR;
            }
            code = character;
            format &= ~(UINT)GGO_GLYPH_INDEX;
        }
    }
    return GetGlyphOutlineW(dc, code, format, metrics, size, buffer, matrix);
}

BOOL WINAPI nt31_ExtTextOutW(HDC dc, int x, int y, UINT options, const RECT *rectangle, LPCWSTR text, UINT count,
                             const INT *distances) {
    WCHAR local[64], *characters = local;
    BOOL result = TRUE;
    UINT i;

    if (!old_system() || !(options & (ETO_GLYPH_INDEX | ETO_PDY)) || count == 0)
        return ExtTextOutW(dc, x, y, options, rectangle, text, count, distances);

    if (options & ETO_GLYPH_INDEX) {
        if (count > 64) {
            characters = malloc(count * sizeof(WCHAR));
            if (characters == NULL)
                return FALSE;
        }
        characters_of(dc, (const WORD *)text, count, characters);
        /* A glyph without a character: a space keeps the positions. */
        for (i = 0; i < count; ++i)
            if (characters[i] == 0)
                characters[i] = L' ';
    } else {
        characters = (WCHAR *)text;
    }
    if ((options & ETO_PDY) && distances != NULL) {
        /* Pairs of horizontal and vertical distances: each character at
           its own position. */
        UINT plain = options & ~(UINT)(ETO_GLYPH_INDEX | ETO_PDY);
        for (i = 0; i < count; ++i) {
            if (!ExtTextOutW(dc, x, y, plain, rectangle, &characters[i], 1, NULL))
                result = FALSE;
            plain &= ~(UINT)ETO_OPAQUE;
            x += distances[i * 2];
            y -= distances[i * 2 + 1];
        }
    } else {
        result = ExtTextOutW(dc, x, y, options & ~(UINT)(ETO_GLYPH_INDEX | ETO_PDY), rectangle, characters, count,
                             distances);
    }
    if (characters != local && characters != (WCHAR *)text)
        free(characters);
    return result;
}

BOOL WINAPI nt31_font_char_width_i(HDC dc, UINT first, UINT count, LPWORD glyphs, LPINT widths) {
    UINT i;
    for (i = 0; i < count; ++i) {
        WORD glyph = glyphs != NULL ? glyphs[i] : (WORD)(first + i);
        WCHAR character;
        if (!characters_of(dc, &glyph, 1, &character) || !GetCharWidth32W(dc, character, character, &widths[i]))
            widths[i] = 0;
    }
    return TRUE;
}

BOOL WINAPI nt31_font_text_extent_i(HDC dc, LPWORD glyphs, int count, LPSIZE size) {
    WCHAR local[64], *characters = local;
    BOOL result;
    int i;

    if (count > 64) {
        characters = malloc(count * sizeof(WCHAR));
        if (characters == NULL)
            return FALSE;
    }
    characters_of(dc, glyphs, (UINT)count, characters);
    for (i = 0; i < count; ++i)
        if (characters[i] == 0)
            characters[i] = L' ';
    result = GetTextExtentPoint32W(dc, characters, count, size);
    if (characters != local)
        free(characters);
    return result;
}

/* The simple form: glyphs in the order of the text, and their widths. */
DWORD WINAPI nt31_font_character_placement(HDC dc, LPCWSTR text, int count, int maximum, LPGCP_RESULTSW results,
                                           DWORD flags) {
    SIZE size;
    UINT i, n = (UINT)count;

    if (results != NULL) {
        if (results->nGlyphs < n)
            n = results->nGlyphs;
        if (results->lpGlyphs != NULL &&
            nt31_font_glyph_indices(dc, text, (int)n, (LPWORD)results->lpGlyphs, 0) == GDI_ERROR)
            return 0;
        for (i = 0; i < n; ++i) {
            if (results->lpDx != NULL)
                GetCharWidth32W(dc, text[i], text[i], &results->lpDx[i]);
            if (results->lpOrder != NULL)
                results->lpOrder[i] = i;
        }
        results->nGlyphs = n;
        results->nMaxFit = (int)n;
    }
    if (!GetTextExtentPoint32W(dc, text, count, &size))
        return 0;
    return MAKELONG(size.cx, size.cy);
}
