// Real browser, FatFs and artwork path, with a read-only FAT16 image in test ROM.
#include <gba.h>
#include <string.h>
#include "ezkernel.h"
#include "lang.h"
#include "diskio.h"
#include "breeze.h"

extern FATFS EZcardFs;
extern FM_FILE_FS pFilename_buffer[];
extern u32 gl_cheat_count;
extern u16 gl_show_Thumbnail;

DRESULT __wrap_disk_read(BYTE drv,BYTE *dst,LBA_t lba,UINT count) {
    if(lba>=8192 || count>8192-lba)return RES_PARERR;
    memcpy(dst,(const void*)(0x08200000+512*lba),count*512);
    return RES_OK;
}
DRESULT __wrap_disk_write(BYTE drv,const BYTE *src,LBA_t lba,UINT count) {
    return RES_WRPRT;
}
DWORD __wrap_get_fattime(void) {return 0x5d100000;}
void __wrap_rtc_enable(void) {}
void __wrap_rtc_disenable(void) {}
int __wrap_rtc_gettime(u8 *data) {memset(data,0,3);return 0;}

int __wrap_main(void) {
    irqInit();
    irqEnable(IRQ_VBLANK);
    REG_IME=1;
    SetMode(MODE_3|BG2_ENABLE);
    LoadEnglish();
    if(f_mount(&EZcardFs,"",1)!=FR_OK)for(;;){}
    // Opening a new entry must clear selections, even if the file cannot boot.
    strcpy(pFilename_buffer[0].filename,"TEST.TXT");
    gl_cheat_count=12;
    if(SD_list_MENU(0,0,0xbb) || gl_cheat_count)for(;;){}
    gl_show_Thumbnail=1;
    bzBrowser(0);
    return 0;
}
