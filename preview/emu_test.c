// Emulator only. Compare each NOR write against an independent ROM fixture.
#include <gba.h>
#include <string.h>
#include "ff.h"
#include "ezkernel.h"
#include "NORflash_OP.h"
#include "diskio.h"
extern FATFS EZcardFs;
extern u8 NOR_FAT_buffer[];
extern u32 LoadEMU2NOR(TCHAR *,u32,u32);
#define EXPECTED ((const u8 *)0x08600000)
#define CONFIG ((volatile u32 *)0x081fff00)
#define BASE 0x800000
#define BLOCK 0x20000
static u32 written, erased, checked, saved, error;
DRESULT __wrap_disk_read(BYTE drv,BYTE *dst,LBA_t lba,UINT count) {
    if(lba>=8192 || count>8192-lba)return RES_PARERR;
    memcpy(dst,(const void*)(0x08200000+512*lba),count*512);
    // Fault 4 changes the first tail sector between preflight and reuse.
    // The fixture stores game clusters first, followed by its directory.
    static unsigned tailReads;
    if(CONFIG[2]==4 && lba==41+2+256 && ++tailReads==2) dst[0]^=1;
    return RES_OK;
}
DRESULT __wrap_disk_write(BYTE drv,const BYTE *data,LBA_t lba,UINT count) {
    return RES_WRPRT;
}
DWORD __wrap_get_fattime(void) {return 0x5d100000;}
u32 __wrap_Check_NOR_flash(void) {return 1;}
u32 __wrap_Find_NOR_space(u32 n) {
    if(n!=CONFIG[1]) error=__LINE__;
    if(CONFIG[2]==3)return 0;
    memset(NOR_FAT_buffer,255,n/BLOCK);
    return BASE;
}
u16 __wrap_Read_S98NOR_ID(void) { return CONFIG[2]==5 ? 0 : NOR_ID; }
int __wrap_Block_Erase(u32 a) {
    if(a!=BASE+written || erased!=written) error=__LINE__;
    if(CONFIG[2]==6)return 0;
    erased+=BLOCK;
    return 1;
}
int __wrap_WriteFlash_with64word(u32 a,u8 *p,u32 n) {
    if(a!=BASE+written || n!=BLOCK || erased!=written+BLOCK ||
       memcmp(p,EXPECTED+written,BLOCK)) error=__LINE__;
    if(CONFIG[2]==7)return 0;
    written+=BLOCK;
    return 1;
}
int __wrap_bzVerify(void) {return 1;}
int __wrap_bzCompareBlock(u32 a,const u8 *p) {
    if(a!=BASE+checked || erased!=checked+BLOCK || memcmp(p,EXPECTED+checked,BLOCK))error=__LINE__;
    if(written==checked) {
        // An unused second half of a 256 KiB allocation only needs erasing.
        if(erased!=CONFIG[1])error=__LINE__;
        for(unsigned i=0;i<BLOCK;i++)if(p[i]!=255)error=__LINE__;
    } else if(written!=checked+BLOCK)error=__LINE__;
    checked+=BLOCK;
    return checked/BLOCK!=CONFIG[2];
}
int __wrap_CommitCatalog(void) {
    FM_NOR_FS *entry=pNorFS;
    if(checked!=CONFIG[1] || erased!=checked)error=__LINE__;
    if(entry->rompage!=64 || entry->filesize!=CONFIG[1] ||
       entry->savemode!=0xee || entry->reserved1!=CONFIG[0]) error=__LINE__;
    if(CONFIG[2]==8)return 0;
    saved=3;
    return 1;
}
int __wrap_main(void) {
    volatile u32 *r=(volatile u32 *)0x06015000;
    if(f_mount(&EZcardFs,"",1)!=FR_OK || f_chdir("/GAMES")!=FR_OK)for(;;){}
    const char *names[]={"","TEST.GBC","TEST.GB","TEST.NES","TEST.GG","TEST.SMS","TEST.LNX"};
    TCHAR *file=(TCHAR*)names[CONFIG[0]];
#ifdef BREEZE_S8
    extern u32 Check_file_type(char *);
    extern int bzSaveName(char *,const char *);
    char save[104];
    if(Check_file_type(file)!=CONFIG[0] || Check_file_type("TEST.sg")!=255 ||
       Check_file_type("TEST.gG")!=4 || Check_file_type("TEST.sms")!=5) error=__LINE__;
    if(CONFIG[0]>=4 && (!bzSaveName(save,file) ||
        strcmp(save,CONFIG[0]==4?"TEST.GG.esv":CONFIG[0]==5?"TEST.SMS.esv":"TEST.LNX.esv"))) error=__LINE__;
#endif
    r[1]=LoadEMU2NOR(file,0,CONFIG[0]);
    if(!r[1]) {
        extern u32 game_total_NOR;
        game_total_NOR=1;
        const u32 *ref=NorReference(0);
        if(!ref) error=__LINE__;
        else for(unsigned i=0;i<CONFIG[1]/BLOCK;i++)r[7+i]=ref[i];
    }
    r[6]=NOR_FAT_buffer[0];
    r[2]=error; r[3]=erased; r[4]=checked; r[5]=saved;
    r[0]=0x54455354;
    for(;;){}
}
