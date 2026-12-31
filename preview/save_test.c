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
static int compact,bank,markerFail,bankCommands,writeCalls,declineBlank;
static u32 pending;
static u16 bootMarker[256];
u16 __wrap_Read_sav_info(u32 idx){return bootMarker[idx];}
static u8 second;
extern u8 Process_savefile(u32,TCHAR*,u32,BYTE);
extern u32 FAT_table_buffer[];
void __wrap_Bank_Switching(u8 b){bankCommands++;bank=b;}
int __wrap_Save_sav_info(u16 *data,u32 n){
    if(markerFail) return 0;
    memcpy(bootMarker,data,n);
    pending=data[1]*512;
    return 1;
}
void __wrap_bzNotice(const char *a,const char *b){}
static int confirmations,decline,failLoad,renames,failRename,persistent;
int __wrap_bzConfirm(const char *a,const char *b){
    confirmations++;
    return !decline && strcmp(a,"Retry marker read?");
}
int __wrap_bzConfirmFile(const char *a,const char *b,const char *file){ return __wrap_bzConfirm(a,b) && !(declineBlank && !strcmp(a,"SD save is blank")); }
extern FRESULT __real_f_rename(const TCHAR *from,const TCHAR *to);
FRESULT __wrap_f_rename(const TCHAR *from,const TCHAR *to) {
    if(++renames==failRename || (persistent && renames>failRename)) return FR_DISK_ERR;
    return __real_f_rename(from,to);
}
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
void __wrap_WriteSram(u32 addr,u8 *buf,u32 size){
    writeCalls++;
    if(bank && failLoad==1) return;
    if(bank && failLoad!=2) second=buf[0];
    else pattern=buf[0];
}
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
#define TEST(t) do{++result[1];result[3]=__LINE__;if(!(t))for(;;){} }while(0)
#define FILE_NAME "Sample (USA).sav"
#define PRIMARY "/SAVER/" FILE_NAME
#define STAGE "/SAVER/Breeze/New/" FILE_NAME
#define INTERRUPTED "/SAVER/Breeze/Interrupted/" FILE_NAME
#define BACKUP(i) "/SAVER/Breeze/" #i "/" FILE_NAME
static int remount(int fresh) {
    if(fresh) {
        allocated=0;
        compact=1;
        memset(present,0,sizeof present);
    }
    return f_mount(&EZcardFs,"",1)==FR_OK;
}
int __wrap_main(void) {
    SetMode(MODE_3|BG2_ENABLE);
    result[1]=0;
    // Invalid requests must stop in the real FatFs adapter before DMA.
    extern DRESULT __real_disk_read(BYTE,BYTE *,LBA_t,UINT);
    extern DRESULT __real_disk_write(BYTE,const BYTE *,LBA_t,UINT);
    static const struct { BYTE drive; LBA_t sector; UINT count; } invalid[]={
        {1,0,1}, {0,0,0}, {0,0,65536}, {0,0xffffffffUL,2}
    };
    for(unsigned i=0;i<sizeof invalid/sizeof *invalid;i++){
        TEST(__real_disk_read(invalid[i].drive,pReadCache,invalid[i].sector,invalid[i].count)==RES_PARERR);
        TEST(__real_disk_write(invalid[i].drive,pReadCache,invalid[i].sector,invalid[i].count)==RES_PARERR);
    }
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
    TEST(bzRestoreSlot(FILE_NAME,3,8192) && has(PRIMARY,2) && has(BACKUP(1),5));
    TEST(!bzRestoreSlot(FILE_NAME,4,8192));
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
    TEST(bzRestoreSlot("Erase.sav",1,512) && bzLoad("Erase.sav",512) && pattern==255);
    TEST(bzRestoreSlot("Erase.sav",1,512) && bzLoad("Erase.sav",512) && pattern==17);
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
    // A dropped bank-one write or a stuck selector must stop before scheduling
    // backup. A bank-zero check done before writing bank one would miss case 2.
    for(failLoad=1;failLoad<=2;failLoad++){
        pending=0;pattern=0;second=0xee;
        TEST(Process_savefile(0,"Large.gba",0x1000000,0x31)!=0 && !pending && !bank);
        int saved=failLoad;
        failLoad=0;
        TEST(bzLoad("Large.sav",131072) && pattern==19 && second==91 && !bank);
        failLoad=saved;
    }
    failLoad=0;
    // Fail each publication and rotation rename, reboot and back up again.
    // Then repeat with all later renames blocked, including rollback.
    for(int repeat=0;repeat<2;repeat++) for(int stop=1;stop<=5;stop++) {
        TEST(remount(1));
        for(pattern=1;pattern<=5;pattern++) TEST(bzBackup(FILE_NAME,8192));
        TEST(has(PRIMARY,5) && has(BACKUP(1),4) && has(BACKUP(2),3) && has(BACKUP(3),2));
        renames=0;failRename=stop;persistent=repeat;
        int published=bzRestoreSlot(FILE_NAME,3,8192);
        failRename=persistent=0;
        TEST(renames>=stop && published==(stop>2));
        if(!published) TEST(has(BACKUP(1),4) && has(BACKUP(2),3) && has(BACKUP(3),2));
        TEST(remount(0) && bzRecover(FILE_NAME));
        TEST(has(PRIMARY,published?2:5) && has(INTERRUPTED,published?5:2));
        pattern=6;
        TEST(bzBackup(FILE_NAME,8192) && has(PRIMARY,6));
        TEST(has(BACKUP(1),published?2:5) && has(INTERRUPTED,published?5:2));
    }
    // Reject an alias at every point in the save lifecycle before writing SRAM.
    const char *names[]={"/SAVER/Sample Title.sav","/SAVER/Breeze/1/Sample Title.sav",
        "/SAVER/Breeze/2/Sample Title.sav","/SAVER/Breeze/3/Sample Title.sav",
        "/SAVER/Breeze/New/Sample Title.sav","/SAVER/Breeze/Previous/Sample Title.sav"};
    TEST(remount(1));
    pattern=43;
    TEST(bzBackup("Sample Title.sav",8192));
    FILINFO info;
    TEST(f_stat(names[0],&info)==FR_OK && !strcmp(info.altname,"SAMPLE~1.SAV"));
    for(int i=0;i<6;i++) {
        if(i) TEST(f_rename(names[0],names[i])==FR_OK);
        pattern=57;pending=0;
        TEST(Process_savefile(0,"SAMPLE~1.gba",8192,0x22)!=0 && !pending && pattern==57);
        TEST(!bzBackup("SAMPLE~1.sav",8192) && !bzRestoreSlot("SAMPLE~1.sav",1,8192));
        TEST(has(names[i],43));
        if(i) TEST(f_rename(names[i],names[0])==FR_OK);
    }
    TEST(bzLoad("SAMPLE TITLE.sav",8192) && pattern==43);
    TEST(!bzNameEqual("\x81\x41.gba","\x81\x61.gba"));
    TEST(bzSaveName(key,"\x81\x41.gba") && bzCreate(key,8192));
    TEST(bzSaveName(key,"\x81\x61.gba") && bzCreate(key,8192));
    TEST(Make_mde_file("Sample Title.gba",3)==0 && Check_mde_file("Sample Title.gba")==3);
    TEST(Check_mde_file("SAMPLE~1.gba")==0xff && Make_mde_file("SAMPLE~1.gba",5)==2);
    TEST(Check_mde_file("Sample Title.gba")==3);
    // Wrong-size slots cannot become live without a matching save mode.
    TEST(remount(1));
    pattern=29;
    TEST(bzBackup("Tiny.gb.esv",8192));
    TEST(f_rename("/SAVER/Tiny.gb.esv","/SAVER/Breeze/1/Tiny.gb.esv")==FR_OK);
    TEST(!bzRestoreSlot("Tiny.gb.esv",1,65536) && !bzRestoreSlot("Tiny.gb.esv",1,BZ_UNKNOWN_SIZE));
    TEST(!bzRestoreSlot("Tiny.gb.esv",1,8192) && !bzRecover("Tiny.gb.esv"));
    TEST(bzFileStatus("/SAVER/Tiny.gb.esv")==0 && has("/SAVER/Breeze/1/Tiny.gb.esv",29));
    pattern=42;
    TEST(bzBackup(FILE_NAME,8192) && f_rename(PRIMARY,BACKUP(1))==FR_OK);
    TEST(!bzRestoreSlot(FILE_NAME,1,512) && !bzRestoreSlot(FILE_NAME,1,0));
    // Automatic recovery must leave a differently sized slot in place.
    const char *prior="/SAVER/Breeze/Previous/" FILE_NAME;
    TEST(f_rename(BACKUP(1),prior)==FR_OK);
    TEST(!bzLoad(FILE_NAME,512) && !bzBackup(FILE_NAME,512));
    TEST(!bzFileStatus(PRIMARY) && has(prior,42));
    TEST(f_rename(prior,BACKUP(1))==FR_OK);
    pattern=61;pending=0;
    TEST(!bzLoad(FILE_NAME,512) && !bzBackup(FILE_NAME,512));
    TEST(Process_savefile(0,"Sample (USA).gba",8192,0x21)!=0 && !pending && pattern==61);
    TEST(!bzFileStatus(PRIMARY) && has(BACKUP(1),42));
    TEST(!bzFileStatus(PRIMARY) && bzRestoreSlot(FILE_NAME,1,BZ_UNKNOWN_SIZE) && has(PRIMARY,42));
    TEST(f_rename(PRIMARY,"/SAVER/Tiny.gb.esv")==FR_OK);
    pattern=31;
    TEST(bzBackup("Right.gb.esv",65536));
    TEST(f_rename("/SAVER/Right.gb.esv","/SAVER/Breeze/2/Tiny.gb.esv")==FR_OK);
    TEST(bzRestoreSlot("Tiny.gb.esv",2,65536) && bzLoad("Tiny.gb.esv",65536) && pattern==31);
    TEST(has("/SAVER/Breeze/Interrupted/Tiny.gb.esv",42) && has("/SAVER/Breeze/1/Tiny.gb.esv",29));
    // An unclaimed T10 .esv could belong to a T9 game with a second extension.
    // Declining must leave the live file, history and SRAM alone.
    TEST(remount(1));
    pattern=38;TEST(bzBackup("Alpha.gb.esv",65536));
    pattern=39;TEST(bzBackup("Alpha.gb.esv",65536));
    decline=1;confirmations=pending=0;pattern=44;
    TEST(Process_savefile(2,"Alpha.gb",262144,0xee)!=0 && !pending && pattern==44 && confirmations==1);
    TEST(!bzRestoreSlot("Alpha.gb.esv",1,65536) && confirmations==2);
    TEST(bzFileStatus("/SAVER/Breeze/Owners/Alpha.gb.esv")==0);
    TEST(bzFileStatus("/SAVER/Breeze/1/Alpha.gb.esv")==1);
    decline=0;
    TEST(!Process_savefile(2,"Alpha.gb",262144,0xee) && pattern==39 && confirmations==3);
    TEST(bzFileStatus("/SAVER/Breeze/Owners/Alpha.gb.esv")==1);
    TEST(remount(0) && !Process_savefile(2,"Alpha.gb",262144,0xee) && confirmations==3);
    // A claimed full-name file cannot be reimported as another game's legacy save.
    TEST(!Process_savefile(3,"Alpha.gb.nes",262144,0xee) && pattern==255 && confirmations==3);
    TEST(bzLoad("Alpha.gb.esv",65536) && pattern==39);
    TEST(bzRestoreSlot("Alpha.gb.esv",1,65536) && bzLoad("Alpha.gb.esv",65536) && pattern==38);
    // History alone also requires a claim before any automatic recovery.
    TEST(remount(1));
    pattern=37;TEST(bzBackup("Only.gb.esv",65536));
    TEST(f_rename("/SAVER/Only.gb.esv","/SAVER/Breeze/1/Only.gb.esv")==FR_OK);
    decline=1;confirmations=pending=0;pattern=41;
    TEST(Process_savefile(2,"Only.gb",262144,0xee)!=0 && !pending && pattern==41 && confirmations==1);
    TEST(!bzFileStatus("/SAVER/Only.gb.esv") && bzFileStatus("/SAVER/Breeze/1/Only.gb.esv")==1);
    decline=0;
    TEST(!Process_savefile(2,"Only.gb",262144,0xee) && pattern==37 && confirmations==2);
    // A sole slot 3 must not disappear on the first backup of a new blank.
    TEST(f_rename("/SAVER/Only.gb.esv","/SAVER/Breeze/3/Only.gb.esv")==FR_OK);
    pattern=42;pending=0;
    TEST(Process_savefile(2,"Only.gb",262144,0xee)!=0 && !pending && pattern==42);
    TEST(!bzFileStatus("/SAVER/Only.gb.esv") && bzFileStatus("/SAVER/Breeze/3/Only.gb.esv")==1);
    TEST(bzRestoreSlot("Only.gb.esv",3,65536) && bzLoad("Only.gb.esv",65536) && pattern==37);
    // A missing T9 live file must offer the newest committed history in place.
    pattern=26;TEST(bzBackup("Old.esv",65536));
    pattern=29;TEST(bzBackup("Old.esv",65536));
    TEST(f_rename("/SAVER/Breeze/1/Old.esv","/SAVER/Breeze/2/Old.esv")==FR_OK);
    TEST(f_rename("/SAVER/Old.esv","/SAVER/Breeze/1/Old.esv")==FR_OK);
    pattern=40;confirmations=0;
    TEST(!Process_savefile(2,"Old.gb",262144,0xee) && pattern==29 && confirmations==1);
    TEST(!bzFileStatus("/SAVER/Old.esv") && bzFileStatus("/SAVER/Breeze/1/Old.esv")==1);
    TEST(f_unlink("/SAVER/Breeze/1/Old.esv")==FR_OK);
    TEST(!Process_savefile(3,"Old.nes",262144,0xee) && pattern==26 && confirmations==2);
    // An old-shaped FAT short alias must not be offered for migration.
    TEST(remount(1));
    pattern=51;TEST(bzBackup("Sample Title.esv",65536));
    pattern=40;pending=confirmations=0;
    TEST(Process_savefile(2,"SAMPLE~1.gb",262144,0xee)!=0 && !pending && pattern==40 && !confirmations);
    TEST(!bzFileStatus("/SAVER/Breeze/Owners/SAMPLE~1.gb.esv"));
    TEST(bzLoad("Sample Title.esv",65536) && pattern==51);
    decline=1;
    TEST(Process_savefile(2,"Sample Title.gb",262144,0xee)!=0 && confirmations==2);
    TEST(!bzFileStatus("/SAVER/Breeze/Owners/Sample Title.gb.esv"));
    TEST(!bzFileStatus("/SAVER/Sample Title.gb.esv") && bzLoad("Sample Title.esv",65536) && pattern==51);
    decline=0;
    // Upgrading before a T9 backup must not silently overwrite an ambiguous
    // T10 key or record ownership without a game name.
    TEST(remount(1));
    extern u16 gl_auto_save_sel;
    gl_auto_save_sel=1;
    memset(bootMarker,0,sizeof bootMarker);
    bootMarker[0]=0x11;bootMarker[1]=128;
    strcpy((char*)&bootMarker[2],"Upgrade.gb.esv");
    confirmations=0;pattern=87;pending=65536;
    bzPending();
    TEST(!pending && confirmations==1 && !bzFileStatus("/SAVER/Breeze/Owners/Upgrade.gb.esv"));
    TEST(!Process_savefile(2,"Upgrade.gb",262144,0xee) && pattern==87 && confirmations==2);
    pattern=88;
    bzPending();
    TEST(!pending && confirmations==2 && bzLoad("Upgrade.gb.esv",65536) && pattern==88);
    extern FM_NOR_FS pNorFS[];
    game_total_NOR=1;
    strcpy(pNorFS[0].filename,"\x81\x41.gba");
    TEST(!bzDuplicate("\x81\x61.gba"));
    // Exercise the same transfer entry point used by the NOR menu.
    TEST(remount(1));
    bootMarker[0]=0;
    strcpy(pNorFS[0].filename,"Sample (USA).gba");
    pNorFS[0].rompage=64;
    pNorFS[0].reserved1=0;
    pNorFS[0].savemode=0x22;
    TEST(bzManualSaveSize(0)==8192);
    TEST(!bzFramTransfer(1,OP_LOAD) && !bzFramTransfer(0,99));
    for(int erased=0;erased<=255;erased+=255) {
        TEST(remount(1));
        pattern=erased;
        TEST(bzBackup(FILE_NAME,8192));
        pattern=42;declineBlank=1;confirmations=bankCommands=writeCalls=0;
        TEST(!bzFramTransfer(0,OP_LOAD));
        TEST(confirmations==2 && !bankCommands && !writeCalls && pattern==42);
        declineBlank=0;
        TEST(bzFramTransfer(0,OP_LOAD) && confirmations==4 && pattern==erased);
        pattern=42;confirmations=0;
        TEST(bzLoad(FILE_NAME,8192) && pattern==erased && !confirmations);
    }
    TEST(remount(1));
    pattern=19;second=73;
    TEST(bzBackup(FILE_NAME,131072));
    pNorFS[0].savemode=0x31;
    pattern=second=0;confirmations=0;
    TEST(bzFramTransfer(0,OP_LOAD) && pattern==19 && second==73 && confirmations==1);
    // A nonblank upper bank must not trigger a warning for a blank lower one.
    pattern=0;second=63;
    TEST(bzBackup(FILE_NAME,131072));
    pattern=42;second=10;declineBlank=1;
    TEST(bzFramTransfer(0,OP_LOAD) && pattern==0 && second==63 && confirmations==2);
    declineBlank=0;
    TEST(remount(1));
    pattern=19;TEST(bzBackup(FILE_NAME,65536));
    pattern=33;bankCommands=writeCalls=confirmations=0;
    for(int mode=0;mode<3;mode++) {
        pNorFS[0].savemode=mode==0?0:mode==1?0x10:0xff;
        TEST(bzManualSaveSize(0)==(mode?BZ_UNKNOWN_SIZE:0));
        TEST(!bzFramTransfer(0,OP_LOAD) && !bzFramTransfer(0,OP_SAVE));
        TEST(!confirmations && !writeCalls && !bankCommands && pattern==33);
    }
    TEST(bzLoad(FILE_NAME,65536) && pattern==19);
    pNorFS[0].savemode=0x22;
    for(int slot=2;slot<=3;slot++) {
        const char *old=slot==2?BACKUP(2):BACKUP(3);
        TEST(remount(1));
        pattern=21;TEST(bzBackup(FILE_NAME,8192));
        TEST(f_rename(PRIMARY,old)==FR_OK);
        pattern=54;
        TEST(!bzFramTransfer(0,OP_LOAD) && pattern==54 && !bzFileStatus(PRIMARY));
        TEST(bzFramTransfer(0,OP_SAVE) && has(PRIMARY,54) && has(old,21));
        TEST(!bzFileStatus(BACKUP(1)));
    }
    TEST(remount(1));
    strcpy(pNorFS[0].filename,"Only.gb");
    pNorFS[0].reserved1=2;pNorFS[0].savemode=0xee;
    TEST(bzManualSaveSize(0)==65536);
    pattern=29;TEST(bzBackup("Only.gb.esv",65536));
    TEST(f_rename("/SAVER/Only.gb.esv","/SAVER/Breeze/3/Only.gb.esv")==FR_OK);
    pattern=73;confirmations=0;
    TEST(bzFramTransfer(0,OP_SAVE) && confirmations==2);
    TEST(bzLoad("Only.gb.esv",65536) && pattern==73);
    TEST(bzRestoreSlot("Only.gb.esv",3,65536) && bzLoad("Only.gb.esv",65536) && pattern==29);
    // A marker with the correct size but a damaged filename cannot be used.
    TEST(remount(1));
    TEST(bzMarkPending("First.sav",8192));
    ((char*)(bootMarker+2))[0]='B';
    confirmations=0;
    bzPending();
    TEST(!pending && confirmations==2 && !bzFileStatus("/SAVER/Birst.sav"));
    TEST(!bzMarkPending("Bad.esv",8192));
    TEST(!bzMarkPending("Bad.sav",1024));
    result[0]=0x53415645;
    for(;;){}
}
