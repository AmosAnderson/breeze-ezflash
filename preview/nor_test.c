// Emulator-only FW5 directory regression test. Fixtures live in the ROM window.
#include <gba.h>
#include <string.h>
#include "ezkernel.h"
#include "NORflash_OP.h"
#include "lang.h"
#include "draw.h"
#include "breeze.h"
extern u32 game_total_NOR;
extern u16 SET_info_buffer[512];
extern void Show_ICON_filename_NOR(u32 offset, u32 selected);
extern void Show_free_space(void);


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
    if(bzOwnsFram(game_total_NOR) || bzOwnsFram(1))for(;;){}
    result[7] = bzOwnsFram(0);
    result[0] = 0x54455354;
    for (;;) {}
}
