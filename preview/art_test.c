// Real browser, FatFs and artwork path, with a synthetic FAT16 image in test ROM.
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

static int fixture(const char *tag){return !memcmp((void*)0x080ffff0,tag,4);}

// Only WRIT uses a sector overlay. Its two-folder image leaves these
// folder slots unused, so the production memory budget remains testable.
extern FM_Folder_FS pFolder[];
static unsigned sectors[32],used;
static BYTE *sector(unsigned lba,int create){
    unsigned i=0;
    while(i<used && sectors[i]!=lba)i++;
    if(i==used){
        if(!create || used==32)return NULL;
        sectors[used++]=lba;
    }
    return (BYTE*)(pFolder+64)+i*512;
}
DRESULT __wrap_disk_read(BYTE drv,BYTE *dst,LBA_t lba,UINT count) {
    if(lba>=8192 || count>8192-lba)return RES_PARERR;
    while(count--){
        BYTE *copy=sector(lba,0);
        memcpy(dst,copy?copy:(const BYTE*)(0x08200000+512*lba),512);
        ++lba;dst+=512;
    }
    return RES_OK;
}
DRESULT __wrap_disk_write(BYTE drv,const BYTE *src,LBA_t lba,UINT count) {
    if(fixture("DUPE")) *(vu16*)0x06015000=1;
    if(!fixture("WRIT") && !fixture("SCAN") && !fixture("SAVE"))return RES_WRPRT;
    while(count--){
        BYTE *dst=sector(lba++,1);
        if(!dst)return RES_ERROR;
        memcpy(dst,src,512);src+=512;
    }
    return RES_OK;
}
FRESULT __real_f_chdir(const TCHAR *);
FRESULT __wrap_f_chdir(const TCHAR *path){
    static unsigned visits;
    if(fixture("GONE") && !strcmp(path,"/GAMES") && ++visits==3)return FR_NO_PATH;
    return __real_f_chdir(path);
}
u32 __real_crc32(u8 *,u32);
u32 __wrap_crc32(u8 *s,u32 n){
    if(fixture("WRIT") && ((n==6 && !memcmp(s,"ZZ.NES",6)) ||
                           (n==7 && !memcmp(s,"ABC.GBA",7))))return 42;
    return __real_crc32(s,n);
}
DWORD __wrap_get_fattime(void) {return 0x5d100000;}
void __wrap_rtc_enable(void) {}
void __wrap_rtc_disenable(void) {}
int __wrap_rtc_gettime(u8 *data) {memset(data,0,3);return 0;}

// Optional catalog for boot and display-order checks on the read-only disk.
u32 __wrap_Check_NOR_flash(void) {
    game_total_NOR=0;
    if(fixture("SCAN") || fixture("FAIL")) {
        game_total_NOR=1;
        strcpy(pNorFS[0].filename,"ABC.GBA");
        pNorFS[0].rompage=64;
        pNorFS[0].filesize=0x40000;
    }
    if(fixture("CART") || fixture("DUPE") || fixture("WRIT")){
        game_total_NOR=3;
        strcpy(pNorFS[0].filename,"ZZ.NES");
        strcpy(pNorFS[1].filename,fixture("DUPE")?"zz.nes":"ABC.GBA");
        strcpy(pNorFS[2].filename,"BA.GB");
        for(unsigned i=0;i<3;i++){
            pNorFS[i].filesize=(i+1)<<20;
            pNorFS[i].rompage=64+i*32;
        }
    }
    return 1;
}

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
