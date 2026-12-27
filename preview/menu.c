// Emulator preview only. No SD, NOR, save files, or hardware clock.
#include <gba.h>
#include <string.h>
#include "ezkernel.h"
#include "draw.h"
#include "lang.h"
extern FM_FILE_FS pFilename_buffer[];
extern u32 game_total_SD, folder_total;
extern u16 gl_auto_save_sel;
extern void Show_ICON_filename_SD(u32, u32, u32);
extern void Show_game_num(u32, u32);
extern u32 Setting_window(void);
static u16 settings[512] = {[address_auto_save_sel] = 1};
u16 __wrap_Read_SET_info(u32 index) { return settings[index]; }
void __wrap_Save_SET_info(u16 *src, u32 size) { memcpy(settings,src,sizeof settings); }
void __wrap_rtc_enable(void) {}
void __wrap_rtc_disenable(void) {}
static u8 clockData[7] = {0x26,0x12,0x26,6,0x12,0x45,0x00};
int __wrap_rtc_get(u8 *data) { memcpy(data,clockData,7); return 0; }
void __wrap_rtc_set(u8 *data) { memcpy(clockData,data,7); }
int __wrap_main(void) {
    irqInit();
    irqEnable(IRQ_VBLANK);
    REG_IME = 1;
    SetMode(MODE_3 | BG2_ENABLE);
    LoadEnglish();
    static const char *names[] = {
        "Advance Wars (USA).gba", "Castlevania - Aria of Sorrow.gba",
        "Final Fantasy VI Advance.gba", "Golden Sun (USA, Europe).gba",
        "Kirby & the Amazing Mirror.gba", "Metroid Fusion (USA).gba",
        "Pok\xA8\xA6mon Emerald (USA).gba", "Super Mario Advance 2.gba",
        "The Legend of Zelda (Europe).gba", "WarioWare, Inc. (USA).gba"
    };
    static const u8 sizes[] = {4,8,8,8,16,8,16,4,16,8};
    game_total_SD = 10;
    folder_total = 0;
    for (unsigned i=0; i<10; ++i) {
        strcpy(pFilename_buffer[i].filename,names[i]);
        pFilename_buffer[i].filesize = sizes[i]<<20;
    }
    gl_auto_save_sel=1;
    unsigned row=5;
    for (;;) {
        DrawPic(gImage_SD,0,0,240,160,0,0,1);
        Show_ICON_filename_SD(0,row,0);
        Show_game_num(row+1,SD_list);
        DrawHZText12("12:45:00",0,120,3,gl_color_text,1);
        unsigned keys;
        do { VBlankIntrWait(); scanKeys(); keys=keysDown(); }
        while (!(keys & (KEY_UP|KEY_DOWN|KEY_R|KEY_L)));
        if (keys & KEY_DOWN) row=(row+1)%10;
        if (keys & KEY_UP) row=(row+9)%10;
        if (keys & (KEY_R|KEY_L)) {
            do { VBlankIntrWait(); scanKeys(); } while (keysHeld() & (KEY_L | KEY_R));
            DrawPic(gImage_SET,0,0,240,160,0,0,1);
            Setting_window();
        }
    }
}
