// ARM test with real FatFs on a sparse, synthetic FAT16 SD card.
// Only the emulated test program uses the unused browser list for disk storage.
#include <gba.h>
#include <string.h>
#include "ezkernel.h"
#include "diskio.h"
#include "breeze.h"
#include "Ezcard_OP.h"
#include "GBApatch.h"
extern FM_FILE_FS pFilename_buffer[];
extern FATFS EZcardFs;
// Compress uniform data sectors so that both SRAM banks fit in the test.
static u16 ids[160];
static u8 uniform[1536],present[1536];
static int compact,bank,markerFail;
static u32 pending;
static u8 second;
extern u8 Process_savefile(u32,TCHAR*,u32,BYTE);
extern u32 FAT_table_buffer[];
void __wrap_Bank_Switching(u8 b){bank=b;}
int __wrap_Save_sav_info(u16 *data,u32 n){
    if(markerFail) return 0;
    pending=data[1]*512;
    return 1;
}
void __wrap_bzNotice(const char *a,const char *b){}
int __wrap_bzConfirm(const char *a,const char *b){return 1;}
static u8 extra[60*512] EWRAM_BSS;
static u8 *sector(unsigned i){return i<100?(u8*)pFilename_buffer+512*i:extra+512*(i-100);}
static u16 allocated;
static int fault;
static int mirrorFailed;
static u8 pattern;
static vu32 *const result=(vu32 *)0x06014000;
DWORD __wrap_get_fattime(void) {return 0x5d100000;}
DRESULT __wrap_disk_read(BYTE drv,BYTE *data,LBA_t lba,UINT count) {
    while(count--){
        unsigned i=0;
        while(i<allocated && ids[i]!=lba) i++;
        if(compact && lba<1536 && present[lba]) memset(data,uniform[lba],512);
        else if(i<allocated)memcpy(data,sector(i),512);
        else if(lba<2 || lba==33)memcpy(data,(void*)(0x08100000+(lba?512:0)),512);
        else memset(data,0,512);
        result[2]=allocated;data+=512;lba++;
    }
    return RES_OK;
}
DRESULT __wrap_disk_write(BYTE drv,const BYTE *data,LBA_t lba,UINT count) {
    while(count--){
        unsigned i=0;
        if(compact && lba<1536) {
            unsigned j=1;
            while(j<512 && data[j]==data[0]) j++;
            present[lba]=(j==512);
            if(j==512){uniform[lba]=data[0];data+=512;lba++;continue;}
        }
        if(fault==4)return RES_WRPRT;
        if(fault==3 && lba>=33 && lba<65){mirrorFailed=1;return RES_ERROR;}
        if(fault==1 && data[0]==pattern && data[511]==pattern)return RES_ERROR;
        while(i<allocated && ids[i]!=lba)i++;
        if(i==160)return RES_ERROR;
        if(i==allocated)ids[allocated++]=lba;
        memcpy(sector(i),data,512);
        if(fault==2 && data[0]==pattern && data[511]==pattern)sector(i)[147]^=1;
        result[2]=allocated;data+=512;lba++;
    }
    return RES_OK;
}
void __wrap_SetRampage(u16 p){bank=p;}
void __wrap_ReadSram(u32 addr,u8 *buf,u32 size){memset(buf,bank?second:pattern,size);}
void __wrap_WriteSram(u32 addr,u8 *buf,u32 size){if(bank)second=buf[0];else pattern=buf[0];}
static int has(const char *file,int val) {
    FIL f;UINT n;u8 block[512];
    if(f_open(&f,file,FA_READ)!=FR_OK)return 0;
    int ok=f_size(&f)==8192;
    for(int i=0;i<16 && ok;i++){
        ok=f_read(&f,block,512,&n)==FR_OK && n==512;
        for(int j=0;j<512;j++)if(block[j]!=val)ok=0;
    }
    return f_close(&f)==FR_OK && ok;
}
#define TEST(t) do{++result[1];if(!(t))for(;;){} }while(0)
#define FILE_NAME "Sample (USA).sav"
#define PRIMARY "/SAVER/" FILE_NAME
#define STAGE "/SAVER/Breeze/New/" FILE_NAME
#define INTERRUPTED "/SAVER/Breeze/Interrupted/" FILE_NAME
#define BACKUP(i) "/SAVER/Breeze/" #i "/" FILE_NAME
int __wrap_main(void) {
    SetMode(MODE_3|BG2_ENABLE);
    result[1]=0;
    TEST(f_mount(&EZcardFs,"",1)==FR_OK);
    TEST(EZcardFs.n_fats==2 && EZcardFs.fatbase==1 && EZcardFs.fsize==32);
    TEST(f_stat("/SAVER",NULL)==FR_NO_FILE && Check_mde_file("Test.gba")==0);
    TEST(Make_mde_file("Test.gba",5)==0 && f_stat("/SAVER/Test.mde",NULL)==FR_OK);
    TEST(Check_mde_file("Test.gba")==5);
    TEST(Make_mde_file("Test.gba",6)==2 && Check_mde_file("Test.gba")==5);
    fault=4;
    TEST(Make_mde_file("Test.gba",3)==2);
    fault=0;
    TEST(Check_mde_file("Test.gba")==5);
    TEST(Make_mde_file("Test.gba",2)==0 && Check_mde_file("Test.gba")==2);
    TEST(Make_mde_file("Test.gba",0)==0 && Check_mde_file("Test.gba")==0);
    char cwd[8];
    TEST(f_getcwd(cwd,sizeof cwd)==FR_OK && !strcmp(cwd,"/"));
    pattern=255;fault=1;
    TEST(!bzCreate(FILE_NAME,8192));
    fault=0;
    TEST(bzRecover(FILE_NAME) && f_stat(STAGE,NULL)==FR_NO_FILE);
    // Simulate a full card after one allocated sector, then free space and retry.
    DWORD freeBefore=EZcardFs.free_clst;
    EZcardFs.free_clst=1;
    TEST(!bzCreate(FILE_NAME,8192) && f_stat(STAGE,NULL)==FR_NO_FILE);
    EZcardFs.free_clst=freeBefore;
    TEST(bzRecover(FILE_NAME) && bzCreate(FILE_NAME,8192) && has(PRIMARY,255));
    TEST(f_unlink(PRIMARY)==FR_OK);
    // Two unknown interrupted writes must remain recoverable as separate files.
    pattern=71;
    TEST(bzBackup(FILE_NAME,8192) && f_rename(PRIMARY,STAGE)==FR_OK);
    TEST(bzRecover(FILE_NAME) && has(INTERRUPTED,71) && f_stat(PRIMARY,NULL)==FR_NO_FILE);
    pattern=72;
    TEST(bzBackup(FILE_NAME,8192) && f_rename(PRIMARY,STAGE)==FR_OK);
    TEST(bzRecover(FILE_NAME) && has(INTERRUPTED,71) && has(INTERRUPTED ".1",72));
    TEST(bzCreate(FILE_NAME,8192));
    pattern=93;fault=3;
    TEST(!bzBackup(FILE_NAME,8192) && mirrorFailed && EZcardFs.wflag);
    fault=0;
    TEST(has(PRIMARY,255) && !EZcardFs.wflag);
    u8 fat[512],mirror[512];
    __wrap_disk_read(0,fat,1,1);
    __wrap_disk_read(0,mirror,33,1);
    TEST(!memcmp(fat,mirror,512));
    TEST(bzBackup(FILE_NAME,8192) && has(PRIMARY,93));
    // Reuse the sparse disk memory for a fresh round of rotation tests.
    allocated=0;
    TEST(f_mount(&EZcardFs,"",1)==FR_OK);
    TEST(bzCreate(FILE_NAME,8192));
    TEST(has(PRIMARY,255));
    for(pattern=1;pattern<=5;pattern++) TEST(bzBackup(FILE_NAME,8192));
    TEST(has(PRIMARY,5));
    TEST(has(BACKUP(1),4));TEST(has(BACKUP(2),3));TEST(has(BACKUP(3),2));
    pattern=5;
    TEST(bzBackup(FILE_NAME,8192) && has(BACKUP(1),4));
    pattern=0;
    TEST(!bzBackup(FILE_NAME,8192) && has(PRIMARY,5));
    pattern=255;
    TEST(!bzBackup(FILE_NAME,8192) && has(PRIMARY,5));
    TEST(!bzBackup(FILE_NAME,512) && has(PRIMARY,5));
    TEST(bzLoad(FILE_NAME,8192) && pattern==5);
    TEST(bzRestoreSlot(FILE_NAME,3) && has(PRIMARY,2) && has(BACKUP(1),5));
    TEST(!bzRestoreSlot(FILE_NAME,4));
    TEST(f_rename(PRIMARY,STAGE)==FR_OK);
    TEST(bzRecover(FILE_NAME) && has(PRIMARY,5));
    TEST(has(INTERRUPTED,2));
    pattern=88;fault=1;
    TEST(!bzBackup(FILE_NAME,8192));
    fault=0;
    TEST(has(PRIMARY,5));
    fault=2;
    TEST(!bzBackup(FILE_NAME,8192));
    fault=0;
    TEST(has(PRIMARY,5));
    char key[104];
    TEST(bzSaveName(key,"Sample (USA).gba") && !strcmp(key,FILE_NAME));
    TEST(bzSaveName(key,"Sample.gb") && !strcmp(key,"Sample.gb.esv"));
    TEST(!bzSaveName(key,"Sample.zip"));
    TEST(!bzBackup("../fake.sav",8192));
    TEST(!bzBackup("..\\fake.sav",8192));
    TEST(!bzBackup("Sample (USA).sav\nfake.sav",8192) && has(PRIMARY,5));
    TEST(!bzSaveName(key,"Bad\x81.gba"));
    TEST(bzSaveName(key,"A\x81\x5c.gba") && !strcmp(key,"A\x81\x5c.sav"));
    pattern=66;
    TEST(Process_savefile(0,"Sample (USA).gba",0x1000000,0x31)!=0 && !pending && pattern==66);
    TEST(Process_savefile(0,"Sample (USA).gba",0x1000000,0x21)!=0 && !pending && pattern==66);
    TEST(!bzLoad(FILE_NAME,512) && pattern==66);
    TEST(!Process_savefile(0,"Sample (USA).gba",0x1000000,0) && !pending && pattern==66);
    markerFail=1;
    TEST(Process_savefile(0,"Sample (USA).gba",0x1000000,0x22)!=0 && !pending);
    markerFail=0;
    TEST(!Process_savefile(0,"Sample (USA).gba",0x1000000,0x22) && pending==8192);
    TEST(bzCreate("Erase.sav",512));
    pattern=17;
    TEST(bzBackup("Erase.sav",512));
    TEST(bzRestoreSlot("Erase.sav",1) && bzLoad("Erase.sav",512) && pattern==255);
    TEST(bzRestoreSlot("Erase.sav",1) && bzLoad("Erase.sav",512) && pattern==17);
    allocated=0;compact=1;
    TEST(f_mount(&EZcardFs,"",1)==FR_OK);
    TEST(bzCreate("Shared.esv",65536));
    pattern=29;
    TEST(bzBackup("Shared.esv",65536));
    TEST(!Process_savefile(2,"Shared.gb",262144,0xee) && pending==65536 && pattern==29);
    pattern=37;
    TEST(bzBackup("Shared.gb.esv",65536));
    TEST(!Process_savefile(3,"Shared.nes",262144,0xee) && pattern==29);
    TEST(bzLoad("Shared.gb.esv",65536) && pattern==37);
    TEST(bzLoad("Shared.esv",65536) && pattern==29);
    TEST(bzSaveName(key,"Shared.gbc") && !strcmp(key,"Shared.gbc.esv"));
    allocated=0;memset(present,0,sizeof present);
    TEST(f_mount(&EZcardFs,"",1)==FR_OK);
    pattern=19;second=91;
    TEST(bzBackup("Large.sav",131072));
    pattern=second=0;
    TEST(!Process_savefile(0,"Large.gba",0x1000000,0x31) && pending==131072);
    TEST(pattern==19 && second==91 && !bank && FAT_table_buffer[0x1fc/4]==0x31020000);
    result[0]=0x53415645;
    for(;;){}
}
