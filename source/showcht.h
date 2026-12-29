/* Modified by Breeze contributors from EZ-FLASH Air 1.06 (ceab997). */
#pragma once

#include <gba_base.h>
#include "ff.h"

#define MAX_BUF_LEN 6000
#define MAX_KEY_LEN 50
// Leave room for the reset/cheat handler in the 8 KiB add-on patch.
#define MAX_CHEAT_CODES 960

typedef struct CHT_LINE {
    u32 offset:30;
    u32 is_section:1;
    u32 select:1;
} __attribute__((packed, may_alias)) FM_CHT_LINE;

typedef struct ST_entry_ {
    u32 address;
    u32 VAL;
} ST_entry;

u32 Check_cheat_file(TCHAR *gamefilename);
void Open_cht_file(TCHAR *gamefilename, u32 havecht);
