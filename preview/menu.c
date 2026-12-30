// Emulator preview only. No SD, NOR, save files, or hardware clock.
#include <gba.h>
#include <string.h>
#include "ezkernel.h"
#include "draw.h"
#include "lang.h"
#include "breeze.h"
extern u8 NOR_FAT_buffer[];
extern FM_FILE_FS pFilename_buffer[];
extern u32 game_total_SD, folder_total;
extern u16 gl_auto_save_sel;
extern void Show_ICON_filename_SD(u32, u32, u32);
extern void Show_game_num(u32, u32);
extern u32 Setting_window(void);
static u16 settings[512] = {[address_auto_save_sel] = 1};
u16 __wrap_Read_SET_info(u32 index) { return settings[index]; }
int __wrap_Save_SET_info(u16 *src, u32 size) {
    static int attempted;
    if(!attempted++ && *(volatile u32*)0x080ffff0==0x4c494146)return 0;
    if(size>sizeof settings)return 0;
    memcpy(settings,src,size);
    return 1;
}
void __wrap_rtc_enable(void) {}
void __wrap_rtc_disenable(void) {}
static u8 clockData[7] = {0x26,0x12,0x26,6,0x12,0x45,0x00};
int __wrap_rtc_get(u8 *data) { memcpy(data,clockData,7); return 0; }
void __wrap_rtc_set(u8 *data) { for(int i=0;i<7;i++)clockData[i]=_BCD(data[i]); }
// This preview has no filesystem. Use a half-size Breeze splash as sample art.
// art_test.c separately runs the unwrapped loader on a FAT16 image.
u32 __wrap_Load_Thumbnail(char *name) {
    const u16 *src=gImage_splash;
    u16 *dst=(u16*)(pReadCache+0x10036);
    for(int y=0;y<80;y++)
        for(int x=0;x<120;x++)*dst++=src[y*480+x*2];
    return 1;
}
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
    bzDemo=1;
    game_total_NOR=3;
    for(unsigned i=0;i<3;i++){
        unsigned slot=i==0?5:i==1?0:3;
        strcpy(pNorFS[i].filename,names[slot]);
        pNorFS[i].filesize=pFilename_buffer[slot].filesize;
        pNorFS[i].savemode=0x11;
        pNorFS[i].rompage=64+64*i;
        memset(NOR_FAT_buffer+i*64,255,sizes[slot]*8);
    }
    bzSplash();
    bzBrowser(1);
    return 0;
}
