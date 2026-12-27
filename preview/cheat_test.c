// Isolated ARM tests of the actual menu and parser. Only FatFs input is
// simulated, with fixtures held in RAM. No physical card or user ROMs.
#include "../source/showcht.c"

void *fake_heap_end;
u8 pReadCache[MAX_pReadCache_size] EWRAM_BSS;
FIL gfile;
static char data[20000] EWRAM_BSS;
static const char *input;
static int opened, byName;
static volatile u32 *const result = (volatile u32 *)0x06014000;
#define TEST(x) do { ++result[1]; if (!(x)) { result[2] = __LINE__; for (;;) {} } } while (0)

static void fixture(const char *s)
{
    input = s;
    memset(&gfile, 0, sizeof gfile);
    gfile.obj.objsize = strlen(s);
}

FRESULT f_lseek(FIL *file, FSIZE_t pos)
{
    if (pos > f_size(file)) return FR_DISK_ERR;
    file->fptr = pos;
    return FR_OK;
}

TCHAR *f_gets(TCHAR *s, int n, FIL *file)
{
    int i = 0;
    if (!input && !f_eof(file)) {
        const char *line = file->fptr ? "X=0,1\n" : "[G]\n";
        strcpy(s, line);
        file->fptr += strlen(line);
        return s;
    }
    while (!f_eof(file) && i < n-1) {
        s[i++] = input[file->fptr++];
        if (s[i-1] == '\n') break;
    }
    s[i] = 0;
    return i ? s : NULL;
}

FRESULT f_open(FIL *file, const TCHAR *path, BYTE mode)
{
    if (opened || mode != FA_READ) return FR_DISK_ERR;
    if (!strcmp(path, "/CHEAT/Demo.cht") && byName) fixture("[Test]\nOne=0,01");
    else if (!strcmp(path, "Demo.gba")) {
        memset(data, ' ', 0xac);
        strcpy(data+0xac, "ABCD");
        fixture(data);
    } else if (!strcmp(path, "/CHEAT/GameID2cht.bin")) fixture("XXXX0000ABCD0200TAIL");
    else if (!strcmp(path, "/CHEAT/Eng/0200/0200.cht")) fixture("[Test]\nOne=0,02");
    else return FR_NO_FILE;
    opened = 1;
    return FR_OK;
}

FRESULT f_close(FIL *file)
{
    opened = 0;
    return FR_OK;
}

FRESULT f_read(FIL *file, void *dst, UINT bytes, UINT *got)
{
    if (bytes > f_size(file)-file->fptr) bytes = f_size(file)-file->fptr;
    memcpy(dst, input+file->fptr, bytes);
    *got = bytes;
    file->fptr += bytes;
    return FR_OK;
}

int main(void)
{
    char title[MAX_KEY_LEN];
    unsigned total, at;
    result[0] = result[1] = result[2] = 0;
    byName = 1;
    TEST(Check_cheat_file("Demo.gba") == LOCAL_CHEAT && !opened);
    byName = 0;
    TEST(Check_cheat_file("Demo.gba") == 0x30303230 && !opened);
    fixture("[One]\r\nA=01,22\r\nB=02000005,AA,\r\nBB;40002,f3;\n"
            "[Two]\nC=123,7F # note\n[GameInfo]\nName=Sample Game");
    TEST(readMenu(&gfile, title, &total) && total == 5 && !strcmp(title, "Sample Game"));
    rows[total].select = 1; // Group selection must stop at the menu boundary.
    toggleOption(1, total);
    toggleOption(2, total);
    toggleOption(4, total);
    TEST(!rows[1].select && rows[2].select && rows[4].select && rows[total].select);
    TEST(loadSelected(&gfile, total) && gl_cheat_count == 4);
    TEST(pCHEAT[0].address == 5 && pCHEAT[0].VAL == 0xaa);
    TEST(pCHEAT[1].address == 6 && pCHEAT[1].VAL == 0xbb);
    TEST(pCHEAT[2].address == 0x40002 && pCHEAT[2].VAL == 0xf3);
    TEST(pCHEAT[3].address == 0x123 && pCHEAT[3].VAL == 0x7f);
    fixture("[Empty]\n[No trailer]\nA=43,1A");
    TEST(readMenu(&gfile, title, &total) && total == 3);
    at = moveOption(0, total, 0);
    TEST(at == 2 && moveOption(at, total, -10) == 2 && moveOption(at, total, 10) == 2);
    toggleOption(at, total);
    TEST(loadSelected(&gfile, total) && gl_cheat_count == 1 && pCHEAT[0].VAL == 0x1a);
    fixture("[GameInfo]\nName=Info only");
    TEST(readMenu(&gfile, title, &total) && total == 0 && moveOption(0, total, 0) == 0);

    char *p = data;
    for (int i = 0; i < 20; ++i) { memcpy(p, "[A]\nX=1,2\n", 10); p += 10; }
    *p = 0;
    fixture(data);
    TEST(readMenu(&gfile, title, &total) && total == 40);
    TEST(moveOption(10, total, -10) == 1 && moveOption(39, total, 10) == 39);
    TEST(moveOption(1, total, 1) == 3 && moveOption(3, total, -1) == 1);
    fixture("[G]\nOne=0,FF\n[H]\nTwo=1,zz");
    TEST(readMenu(&gfile, title, &total));
    toggleOption(1, total);
    toggleOption(3, total);
    TEST(!loadSelected(&gfile, total) && !gl_cheat_count);
    const char *bad[] = {"", "0", "0,", "0,0ff", "0,1,,2", "3ffff,1,2", "47fff,1,2",
                         "123456789,FF", "0,FF;1,xy", "1,2;;"};
    for (unsigned i = 0; i < sizeof bad/sizeof *bad; ++i) {
        unsigned count = 0;
        TEST(!decode(bad[i], &count));
    }
    unsigned count = MAX_CHEAT_CODES-1;
    TEST(decode("0,aa", &count) && count == MAX_CHEAT_CODES);
    TEST(!decode("1,bb", &count) && count == MAX_CHEAT_CODES);

    memset(data, 'X', 80);
    strcpy(data+80, "=01,01\n");
    memcpy(data, "[G]\n", 4);
    memcpy(data+87, data+4, 76);
    strcpy(data+163, "=01,02");
    fixture(data);
    TEST(readMenu(&gfile, title, &total) && total == 3 && !strcmp(rowLabel(&gfile, 1), rowLabel(&gfile, 2)));
    toggleOption(2, total);
    TEST(loadSelected(&gfile, total) && pCHEAT[0].VAL == 2 && gl_cheat_count == 1);

    memset(data, 'a', 6200);
    memcpy(data, "[G]\nX=0,", 8);
    data[6200] = 0;
    fixture(data);
    TEST(readMenu(&gfile, title, &total) && total == 2);
    toggleOption(1, total);
    TEST(!loadSelected(&gfile, total) && !gl_cheat_count);
    data[3000] = '\n';
    fixture(data);
    TEST(readMenu(&gfile, title, &total));
    toggleOption(1, total);
    TEST(!loadSelected(&gfile, total) && !gl_cheat_count);

    fixture("[No close\r\nON=1,23\n[?#092;]\nOff=2,34\n[GAMEINFO]\nNAME=Demo");
    TEST(readMenu(&gfile, title, &total) && total == 4 && !strcmp(title, "Demo"));
    TEST(!strcmp(rowLabel(&gfile, 0), "No close") && !strcmp(rowLabel(&gfile, 2), "?#092;"));
    fixture("[Spacing]\nOn==123\xa3\xac" "AB\xa1\xa1\xa3\xbb" "321,12\xa1\xa1");
    TEST(readMenu(&gfile, title, &total) && total == 2);
    toggleOption(1, total);
    TEST(loadSelected(&gfile, total) && gl_cheat_count == 2);
    TEST(pCHEAT[0].VAL == 0xab && pCHEAT[1].address == 0x321 && pCHEAT[1].VAL == 0x12);
    input = NULL; // Generated lines, avoiding a large in-memory file.
    gfile.obj.objsize = 4 + 6 * (MAX_ROWS-1);
    TEST(readMenu(&gfile, title, &total) && total == MAX_ROWS);
    TEST(!strcmp(rowLabel(&gfile, total-1), "X"));
    toggleOption(total-1, total);
    TEST(loadSelected(&gfile, total) && gl_cheat_count == 1 && pCHEAT[0].VAL == 1);
    gfile.obj.objsize += 6;
    TEST(!readMenu(&gfile, title, &total));
    result[0] = 0x43485431;
    for (;;) {}
}
