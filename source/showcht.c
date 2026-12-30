/* Modified by Breeze contributors from EZ-FLASH Air 1.06 (ceab997). */
#include <gba_systemcalls.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <gba_base.h>
#include <gba_input.h>

#include "ezkernel.h"
#include "showcht.h"
#include "draw.h"
#include "breeze.h"

extern FIL gfile;
extern void Draw_select_icon(u32 X, u32 Y, u32 mode);

ST_entry pCHEAT[MAX_CHEAT_CODES] EWRAM_BSS;
u32 gl_cheat_count;
static const u16 gl_color_chtBG = RGB(4,8,0xC);

// Menu data shares the temporary ROM read cache. Keep the input line in
// IWRAM and the combined value in EWRAM, as in the stock kernel.
static char buf[MAX_BUF_LEN];
static char value[MAX_BUF_LEN] EWRAM_BSS;
#define MENU_OFFSET 0x2000
#define MAX_ROWS ((MAX_pReadCache_size - MENU_OFFSET) / sizeof(FM_CHT_LINE))
#define PAGE_ROWS 10
#define LOCAL_CHEAT 0xffff
static u32 cached[PAGE_ROWS];
static FM_CHT_LINE *const rows = (FM_CHT_LINE *)(pReadCache + MENU_OFFSET);

static char *trim(char *s)
{
    while (*s == ' ' || *s == '\t') ++s;
    size_t n = strlen(s);
    while (n && strchr(" \t\r\n", s[n-1])) s[--n] = 0;
    return s;
}

// FatFs is configured for byte input with CR preserved. While indexing,
// keep just the head of an oversized line and consume its tail. Never
// decode a partial line, even if the prefix looks like a complete code.
static char *readLine(FIL *file, int indexing)
{
    FSIZE_t start = f_tell(file);
    if (!f_gets(buf, sizeof buf, file) || f_error(file)) return NULL;
    size_t n = strlen(buf);
    if (!n || f_tell(file) - start != n) return NULL;
    if (buf[n-1] != '\n' && !f_eof(file)) {
        if (!indexing) return NULL;
        do {
            if (!f_gets(value, sizeof value, file) || f_error(file)) return NULL;
        } while (!strchr(value, '\n') && !f_eof(file));
    }
    char *line = trim(buf);
    char *comment = strchr(line, '#');
    if (comment && *line != '[') *comment = 0;
    return trim(line);
}

// Some legacy English .cht files omit the closing bracket or wrap a
// heading onto another line. The opening bracket still starts a group.
static char *headingName(char *line)
{
    char *end = strrchr(line, ']');
    if (end) *end = 0;
    return trim(line + 1);
}

static void label(char *dst, const char *s)
{
    size_t n = strlen(s);
    if (n >= MAX_KEY_LEN) n = MAX_KEY_LEN - 1;
    memcpy(dst, s, n);
    dst[n] = 0;
}

// Keep only the ten visible labels. Each row in the rest of the index
// costs four bytes, enough for even the largest bundled cheat lists.
static char *rowLabel(FIL *file, unsigned i)
{
    unsigned slot = i % PAGE_ROWS;
    char *name = (char *)pReadCache + slot * MAX_KEY_LEN;
    if (cached[slot] != i+1) {
        if (f_lseek(file, rows[i].offset) != FR_OK || f_tell(file) != rows[i].offset)
            return NULL;
        char *s = readLine(file, 1);
        if (!s) return NULL;
        if (rows[i].is_section) {
            if (*s != '[') return NULL;
            s = headingName(s);
        }
        else {
            char *eq = strchr(s, '=');
            if (!eq) return NULL;
            *eq = 0;
        }
        label(name, trim(s));
        cached[slot] = i+1;
    }
    return name;
}

// Index each option by its file position. A pair of long names with the
// same displayed prefix must never resolve to each other's cheat codes.
static int readMenu(FIL *file, char *title, unsigned *count)
{
    int inSection = 0, info = 0, comment = 0;
    *count = 0;
    *title = 0;
    memset(cached, 0, sizeof cached);
    if (f_size(file) > 0x3fffffffu || f_lseek(file, 0) != FR_OK) return 0;
    while (!f_eof(file)) {
        u32 offset = f_tell(file);
        char *line = readLine(file, 1);
        if (!line) return 0;
        if (comment || !strncmp(line, "/*", 2)) {
            comment = strstr(line, "*/") == NULL;
            continue;
        }
        if (!*line || *line == '/' || *line == '=') continue;
        int heading = *line == '[';
        if (heading) {
            line = headingName(line);
            info = !strcasecmp(line, "GameInfo");
            inSection = !info;
            if (info) continue;
        } else {
            char *eq = strchr(line, '=');
            if (!eq) continue; // Continuation of the previous option.
            *eq = 0;
            line = trim(line);
            if (info && !strcasecmp(line, "Name")) label(title, trim(eq + 1));
            if (!inSection) continue;
        }
        if (!*line || *count >= MAX_ROWS) return 0;
        FM_CHT_LINE *row = &rows[(*count)++];
        row->is_section = heading;
        row->select = 0;
        row->offset = offset;
    }
    return !comment && !f_error(file);
}

static int hexField(const char **cursor, unsigned limit, u32 *result)
{
    const char *p = *cursor;
    while (*p == ' ' || *p == '\t') ++p;
    if (*p == '0' && (p[1] == 'x' || p[1] == 'X')) p += 2;
    u32 number = 0;
    unsigned n = 0;
    while (*p && *p != ',' && *p != ';') {
        unsigned c = (u8)*p++;
        if (c == ' ' || c == '\t') continue;
        if (++n > limit) return 0;
        if (c >= '0' && c <= '9') c -= '0';
        else if (c >= 'a' && c <= 'f') c -= 'a' - 10;
        else if (c >= 'A' && c <= 'F') c -= 'A' - 10;
        else return 0;
        number = (number << 4) | c;
    }
    *cursor = p;
    *result = number;
    return n != 0;
}

// Each run is an address followed by one or more consecutive bytes.
// A semicolon starts a new run. Publish the count only after all selected
// options have decoded successfully.
static int decode(const char *p, unsigned *count)
{
    if (!*p) return 0;
    while (*p) {
        u32 address;
        if (!hexField(&p, 8, &address) || *p != ',') return 0;
        // Normalize fully qualified GBA RAM addresses to the format
        // consumed by Patch_Reset_Cheat.
        if (address >= 0x02000000 && address < 0x02040000) address -= 0x02000000;
        if (address >= 0x03000000 && address < 0x03008000) address -= 0x03000000 - 0x40000;
        u32 end = address < 0x40000 ? 0x40000 : 0x48000;
        while (*p == ',') {
            ++p;
            u32 byte;
            if (!hexField(&p, 2, &byte) || address >= end || *count >= MAX_CHEAT_CODES)
                return 0;
            pCHEAT[(*count)++] = (ST_entry){address++, byte};
        }
        if (*p == ';') ++p;
    }
    return 1;
}

static int readOption(FIL *file, const FM_CHT_LINE *row, u32 end, unsigned *count)
{
    if (f_lseek(file, row->offset) != FR_OK || f_tell(file) != row->offset)
        return 0;
    char *line = readLine(file, 0);
    char *eq = line ? strchr(line, '=') : NULL;
    if (!eq) return 0;
    if (eq[1] == '=') ++eq; // Some legacy entries use a double separator.
    line = trim(eq + 1);
    size_t used = 0;
    for (;;) {
        size_t n = strlen(line);
        if (n >= sizeof value - used) return 0;
        memcpy(value + used, line, n);
        used += n;
        if (f_tell(file) >= end) break;
        line = readLine(file, 0);
        if (!line) return 0;
        if (!*line || *line == '/' || *line == '[' || strchr(line, '=')) break;
    }
    // The bundled English pack also uses CP936 full-width spaces and
    // punctuation. Normalize just these separators, never guessing digits.
    size_t out = 0;
    for (size_t i = 0; i < used; ++i) {
        u8 c = value[i], next = i+1 < used ? (u8)value[i+1] : 0;
        if (c == 0xa1 && next == 0xa1) { ++i; continue; }
        if (c == 0xa3 && (next == 0xac || next == 0xbb)) {
            c = next == 0xac ? ',' : ';';
            ++i;
        }
        value[out++] = c;
    }
    value[out] = 0;
    return decode(value, count);
}

static int loadSelected(FIL *file, unsigned total)
{
    unsigned count = 0;
    gl_cheat_count = 0;
    for (unsigned i = 0; i < total; i++) {
        if (!rows[i].select) continue;
        u32 end = i+1 < total ? rows[i+1].offset : f_size(file);
        if (!readOption(file, &rows[i], end, &count)) return 0;
    }
    gl_cheat_count = count;
    return 1;
}

static void toggleOption(unsigned at, unsigned total)
{
    if (at >= total || rows[at].is_section) return;
    for (unsigned i = at; i && !rows[i-1].is_section; --i) rows[i-1].select = 0;
    for (unsigned i = at+1; i < total && !rows[i].is_section; ++i) rows[i].select = 0;
    rows[at].select ^= 1;
}

// Work with absolute row numbers, skipping headers even when there are
// consecutive empty groups. Page moves stop on a selectable row.
static unsigned moveOption(unsigned at, unsigned total, int delta)
{
    int dir = delta < 0 ? -1 : 1;
    int i = (int)at + delta;
    if (i < 0) i = 0;
    if (i >= (int)total) i = (int)total - 1;
    int target = i;
    while (i >= 0 && i < (int)total && rows[i].is_section) i += dir;
    if (i >= 0 && i < (int)total) return i;
    i = target;
    while (i >= 0 && i < (int)total && rows[i].is_section) i -= dir;
    return i >= 0 && i < (int)total ? (unsigned)i : total;
}

static int drawOptions(FIL *file, unsigned total, unsigned at, unsigned top)
{
    char number[20];
    Clear(160, 3, 80, 15, gl_color_chtBG, 1);
    sprintf(number, "[%03u/%03u]", at+1, total);
    DrawHZText12(number, 0, 161, 3, gl_color_text, 1);
    for (unsigned i = top; i < total && i < top + PAGE_ROWS; ++i) {
        char *name = rowLabel(file, i);
        if (!name) return 0;
        unsigned y = 20 + (i-top)*14;
        u16 color = i == at ? gl_color_selected : gl_color_text;
        if (rows[i].is_section) {
            Clear(18, y+4, 4, 4, gl_color_text, 1);
            DrawHZText12(name, 30, 28, y, color, 1);
        } else {
            Draw_select_icon(28, y, rows[i].select);
            DrawHZText12(name, 30, 43, y, color, 1);
        }
    }
    return 1;
}

// Use absolute paths so looking up a cheat never changes the active SD folder.
static int openCheat(const char *filename, u32 id)
{
    char path[112];
    if (id == LOCAL_CHEAT) {
        size_t len = strlen(filename);
        if (len < 4 || len >= 100) return 0;
        snprintf(path, sizeof path, "/CHEAT/%.*s.cht", (int)len-4, filename);
    } else {
        unsigned number = 0;
        for (unsigned i = 0; i < 4; ++i) {
            unsigned digit = (id >> (i * 8)) & 255;
            if (digit < '0' || digit > '9') return 0;
            number = number * 10 + digit - '0';
        }
        unsigned folder = number < 2800 ? (number / 200) * 200 : 2800;
        snprintf(path, sizeof path, "/CHEAT/Eng/%04u/%04u.cht", folder, number);
    }
    return f_open(&gfile, path, FA_READ) == FR_OK;
}

u32 Check_cheat_file(TCHAR *gamefilename)
{
    if (openCheat(gamefilename, LOCAL_CHEAT)) {
        f_close(&gfile);
        return LOCAL_CHEAT;
    }
    u32 gameId;
    UINT got;
    if (f_open(&gfile, gamefilename, FA_READ) != FR_OK) return 0;
    int ok = f_lseek(&gfile, 0xac) == FR_OK &&
        f_read(&gfile, &gameId, sizeof gameId, &got) == FR_OK && got == sizeof gameId;
    f_close(&gfile);
    if (!ok || !gameId || f_open(&gfile, "/CHEAT/GameID2cht.bin", FA_READ) != FR_OK)
        return 0;
    UINT bytes = f_size(&gfile) > 0x10000 ? 0x10000 : (UINT)f_size(&gfile);
    ok = f_read(&gfile, pReadCache, bytes, &got) == FR_OK && got == bytes;
    f_close(&gfile);
    if (!ok) return 0;
    for (unsigned pos = 0; pos + 8 <= bytes; pos += 8) {
        u32 pair[2];
        memcpy(pair, pReadCache + pos, sizeof pair);
        if (pair[0] == gameId && pair[1] != LOCAL_CHEAT && openCheat(gamefilename, pair[1])) {
            f_close(&gfile);
            return pair[1];
        }
    }
    return 0;
}

void Open_cht_file(TCHAR *gamefilename, u32 havecht)
{
    gl_cheat_count = 0;
    if (!openCheat(gamefilename, havecht)) {
        bzNotice("Cannot open cheat file", "Check /CHEAT on the microSD");
        return;
    }
    char title[MAX_KEY_LEN];
    unsigned total;
    if (!readMenu(&gfile, title, &total)) {
        f_close(&gfile);
        bzNotice("Cheats not loaded", "Invalid or oversized cheat file");
        return;
    }
    unsigned at = moveOption(0, total, 0);
    if (at == total) {
        f_close(&gfile);
        bzNotice("Cheats not loaded", "No selectable codes");
        return;
    }

    Clear(0, 0, 240, 160, gl_color_chtBG, 1);
    Clear(0, 18, 240, 1, gl_color_selected, 1);
    DrawHZText12(title, 25, 2, 4, gl_color_text, 1);
    unsigned top = 0;
    int redraw = 1;
    for (;;) {
        VBlankIntrWait();
        if (redraw) {
            unsigned old = top;
            if (at < top) top = at;
            if (at >= top + PAGE_ROWS) top = at - PAGE_ROWS + 1;
            if (old != top) Clear(0, 19, 240, 141, gl_color_chtBG, 1);
            if (!drawOptions(&gfile, total, at, top)) {
                f_close(&gfile);
                bzNotice("Cheats not loaded", "Cannot read cheat file");
                return;
            }
            redraw = 0;
        }
        scanKeys();
        u16 down = keysDown(), up = keysUp(), repeat = keysDownRepeat();
        if (up & KEY_B) break;
        if (down & KEY_A) {
            toggleOption(at, total);
            redraw = 1;
        } else {
            int delta = (repeat & KEY_DOWN) ? 1 : (repeat & KEY_UP) ? -1 :
                (repeat & KEY_LEFT) ? -PAGE_ROWS : (repeat & KEY_RIGHT) ? PAGE_ROWS : 0;
            if (delta) {
                at = moveOption(at, total, delta);
                redraw = 1;
            }
        }
    }
    int ok = loadSelected(&gfile, total);
    f_close(&gfile);
    if (!ok) bzNotice("Cheats not loaded", "Invalid codes or selection too big");
}
