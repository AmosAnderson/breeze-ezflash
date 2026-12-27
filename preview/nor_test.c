// Emulator-only FW5 directory regression test. Fixtures live in the ROM window.
#include <gba.h>
#include <string.h>
#include "ezkernel.h"
#include "NORflash_OP.h"
#include "GBApatch.h"
#include "showcht.h"
#include "lang.h"
#include "draw.h"
#include "breeze.h"
extern u32 game_total_NOR;
extern u16 SET_info_buffer[512];
extern void Show_ICON_filename_NOR(u32 offset, u32 selected);
extern void Show_free_space(void);

// Exercise the real add-on planner and the in-memory page writer. No erase
// or program commands are issued by this ROM.
static u32 patchTest(void)
{
    u32 bytes, *words = (u32 *)pReadCache;
    gl_cheat_count = 0;
    gl_reset_on = 1;
    memset(GAMECODE, 0, 4);
    memset(pReadCache, 0xff, 0x20000);
    for (u32 n = 1; n <= 17; n++) {
        if (!PlanNorPatch(pReadCache, 0x20000 + n, 0x11, &bytes) ||
            bytes <= 0x20000 + n || bytes > 0x40000) return __LINE__;
    }
    if (PlanNorPatch(pReadCache, 0xbf, 0x11, &bytes) ||
        PlanNorPatch(pReadCache, 0x2000001, 0x11, &bytes)) return __LINE__;
    // The last page of a 32 MiB ROM must have space for the complete handler.
    if (!PlanNorPatch(pReadCache, 0x2000000, 0x11, &bytes) ||
        bytes != 0x2000000) return __LINE__;
    // A smaller padding run still accommodates a reset-only patch.
    pReadCache[0x1fbff] = 0;
    if (!PlanNorPatch(pReadCache, 0x2000000, 0x11, &bytes) ||
        bytes != 0x2000000) return __LINE__;
    pReadCache[0x1fffd] = 0;
    if (PlanNorPatch(pReadCache, 0x2000000, 0x11, &bytes) ||
        PlanNorPatch(pReadCache, 0x1000000, 0x22, &bytes)) return __LINE__;

    // No available padding in one 128 KiB input page. The second page
    // contains the handler even though both pages fit in one allocation.
    gl_cheat_count = MAX_CHEAT_CODES + 1;
    if (PlanNorPatch(pReadCache, 0x20000, 0x11, &bytes)) return __LINE__;
    gl_cheat_count = MAX_CHEAT_CODES;
    if (!PlanNorPatch(pReadCache, 0x20000, 0x11, &bytes) ||
        bytes <= 0x20000 || bytes > 0x22000) return __LINE__;
    words[0] = 0xea00002e;
    PatchInternal(words, 0x20000, 0);
    GBApatch_NOR(words, 0x20000, 0);
    if (words[0] != 0xea007ffe) return __LINE__;
    memset(pReadCache, 0xff, 0x20000);
    GBApatch_NOR(words, 0x20000, 0x20000);
    if (memcmp(pReadCache, (void *)CHEAT_ReplaceIRQ_start, 4) ||
        pReadCache[bytes - 0x20000] != 0xff) return __LINE__;
    // Out-of-window branch targets must not be dereferenced by the NES probe.
    words[0] = 0xeaffffff;
    GBApatch_Cleanrom_NOR(words, 0);
    if (words[0] != 0xeaffffff) return __LINE__;
    return 0;
}

int __wrap_main(void)
{
    SetMode(MODE_3 | BG2_ENABLE);
    LoadEnglish();
    memset(SET_info_buffer, 0xa5, sizeof SET_info_buffer);
    u32 valid = Check_NOR_flash();
    DrawPic(gImage_NOR,0,0,240,160,0,0,1);
    if (valid) {
        Show_ICON_filename_NOR(0,0);
        Show_free_space();
    } else {
        DrawHZText12((char*)nor_error,0,12,64,gl_color_text,1);
    }
    volatile u32 *result = (volatile u32 *)0x06015000;
    result[1] = valid;
    result[2] = game_total_NOR;
    result[3] = Find_NOR_space(0x40000);
    result[4] = pNorFS[0].rompage;
    for (unsigned i=0; i<512; ++i)
        if (SET_info_buffer[i] != 0xa5a5) for (;;) {}
    memset(pReadCache,0xff,0x20000);
    bzWriteProgress(1024,2048);
    result[5] = bzCompareBlock(0x800000,pReadCache);
    pReadCache[0x1fffe]=0;
    result[6] = bzCompareBlock(0x800000,pReadCache);
    result[7] = patchTest();
    if(bzOwnsFram(game_total_NOR) || bzOwnsFram(1))for(;;){}
    result[8] = bzOwnsFram(0);
    result[0] = 0x54455354;
    for (;;) {}
}
