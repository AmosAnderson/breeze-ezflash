// ARM test with real FatFs on a sparse, synthetic FAT16 SD card.
// Only the emulated test program uses the unused browser list for disk storage.
#include <gba.h>
#include <string.h>
#include "ezkernel.h"
#include "diskio.h"
#include "breeze.h"
#include "Ezcard_OP.h"
extern FM_FILE_FS pFilename_buffer[];
extern FATFS EZcardFs;
static u16 ids[160];
static u8 extra[60*512] EWRAM_BSS;
static u8 *sector(unsigned i){return i<100?(u8*)pFilename_buffer+512*i:extra+512*(i-100);}
static u16 allocated;
static int fault;
static u8 pattern;
static vu32 *const result=(vu32 *)0x06014000;
DWORD __wrap_get_fattime(void) {return 0x5d100000;}
DRESULT __wrap_disk_read(BYTE drv,BYTE *data,LBA_t lba,UINT count) {
    while(count--){
        unsigned i=0;
        while(i<allocated && ids[i]!=lba) i++;
        if(i<allocated)memcpy(data,sector(i),512);
        else if(lba<2)memcpy(data,(void*)(0x08100000+lba*512),512);
        else memset(data,0,512);
        result[2]=allocated;data+=512;lba++;
    }
    return RES_OK;
}
DRESULT __wrap_disk_write(BYTE drv,const BYTE *data,LBA_t lba,UINT count) {
    while(count--){
        unsigned i=0;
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
void __wrap_SetRampage(u16 p){}
void __wrap_ReadSram(u32 addr,u8 *buf,u32 size){memset(buf,pattern,size);}
void __wrap_WriteSram(u32 addr,u8 *buf,u32 size){pattern=buf[0];}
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
#define BACKUP(i) "/SAVER/Breeze/" #i "/" FILE_NAME
int __wrap_main(void) {
    SetMode(MODE_3|BG2_ENABLE);
    result[1]=0;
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
    TEST(bzLoad(FILE_NAME) && pattern==5);
    TEST(bzRestoreSlot(FILE_NAME,3) && has(PRIMARY,2) && has(BACKUP(1),5));
    TEST(!bzRestoreSlot(FILE_NAME,4));
    TEST(f_unlink(PRIMARY)==FR_OK);
    TEST(bzRecover(FILE_NAME) && has(PRIMARY,5));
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
    TEST(bzSaveName(key,"Sample.gb") && !strcmp(key,"Sample.esv"));
    TEST(!bzSaveName(key,"Sample.zip"));
    TEST(!bzBackup("../fake.sav",8192));
    result[0]=0x53415645;
    for(;;){}
}
