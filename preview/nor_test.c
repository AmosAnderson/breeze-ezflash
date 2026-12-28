// Emulator-only FW5 directory regression test. Fixtures live in the ROM window.
#include <gba.h>
#include <string.h>
#include "ezkernel.h"
#include "NORflash_OP.h"
#include "Ezcard_OP.h"
#include "GBApatch.h"
#include "showcht.h"
#include "lang.h"
#include "draw.h"
#include "breeze.h"
extern u32 game_total_NOR;
extern u16 SET_info_buffer[512];
extern u8 NOR_FAT_buffer[NOR_FAT_SIZE];
extern void Show_ICON_filename_NOR(u32 offset, u32 selected);
extern void Show_free_space(void);

// The ROM test supplies immutable flash snapshots and records any repair
// writes in RAM. Failures must stop before touching the next sector.
static unsigned writes,mode,failAt,badWrite;
static u32 committedMap,committedSum;
static int testing;
extern u16 __real_Read_SET_info(u32);
u16 __wrap_Read_SET_info(u32 i){
    return testing && i==address_saveMODE ? mode : __real_Read_SET_info(i);
}
u16 __wrap_Read_S98NOR_ID(void) {return NOR_ID;}
int __wrap_Save_SET_info(u16 *data,u32 n) {
    mode=data[address_saveMODE];
    writes=writes*10+2;
    return failAt!=2 && n==512;
}
int __wrap_Save_info_2_NOR(u32 offset,u16 *data,u32 n) {
    unsigned id=offset==NOR_FAT_offset ? 1 : 3;
    if(id==1) {
        committedMap=crc32((u8*)data,NOR_FAT_SIZE);
        data+=NOR_FAT_SIZE/2;
        n-=NOR_FAT_SIZE;
    }
    u32 *footer=(u32*)((u8*)data+sizeof pNorFS);
    committedSum=footer[0];
    if(n!=sizeof pNorFS+8 || footer[0]!=crc32((u8*)data,sizeof pNorFS) ||
       footer[1]!=0x31435a42 || (id==3 && offset!=NOR_info_offset)) badWrite=1;
    writes=writes*10+id;
    return failAt!=id;
}

static u32 allocatorTest(void) {
    game_total_NOR=0;
    nor_error=NULL;
    memset(NOR_FAT_buffer,0,NOR_FAT_SIZE);
    if(Find_NOR_space(0x20000) || Find_NOR_space(0x60000)) return __LINE__;
    // A run of four free pages at an odd address must be skipped.
    NOR_FAT_buffer[0]=NOR_FAT_buffer[5]=0xff;
    if(Find_NOR_space(0x80000)!=(70<<17)) return __LINE__;
    if(Find_NOR_space(0x40000)!=(66<<17)) return __LINE__;
    if(NOR_FAT_buffer[1] || NOR_FAT_buffer[4]) return __LINE__;
    memset(NOR_FAT_buffer,0xff,NOR_FAT_SIZE-2);
    if(Find_NOR_space(0x40000)!=(1022<<17) || Find_NOR_space(0x40000))
        return __LINE__;
    return 0;
}

// The ROM window represents flash after programming a 128 KiB game into
// a reused 256 KiB allocation. Keep the real verification reads, including
// the fixture with a stuck bit at the very end of the second page.
static unsigned erased,programmed,stopAt,formatting,verify,notices;
FRESULT __wrap_f_open(FIL *file,const TCHAR *path,BYTE flags) {
    if(strcmp(path,"GAME.GBA") || flags!=FA_READ) return FR_NO_FILE;
    file->obj.objsize=0x20000;
    file->fptr=0;
    return FR_OK;
}
FRESULT __wrap_f_lseek(FIL *file,FSIZE_t pos) {
    file->fptr=pos;
    return FR_OK;
}
FRESULT __wrap_f_read(FIL *file,void *dst,UINT size,UINT *read) {
    if(file->fptr+size>f_size(file)) return FR_DISK_ERR;
    memcpy(dst,(const u8*)FlashBase_S98+(u32)file->fptr,size);
    file->fptr+=size;
    *read=size;
    return FR_OK;
}
FRESULT __wrap_f_close(FIL *file) { return FR_OK; }
int __wrap_bzVerify(void) { return verify; }
static unsigned retryKeys, cancelRetry;
u16 __wrap_keysDown(void) {
    if(retryKeys) {
        retryKeys--;
        return cancelRetry && !retryKeys ? KEY_B : KEY_A;
    }
    return KEY_START;
}
u16 __wrap_keysHeld(void) { return KEY_SELECT; }
void __wrap_bzNotice(const char *line,const char *detail) {
    if(strcmp(line,"Erase incomplete")) badWrite=1;
    notices++;
}
void Chip_Reset(void) {}
int Block_Erase(u32 address) {
    if(address!=First_game_address+erased*0x20000 ||
       writes!=(formatting ? 13 : 0)) badWrite=1;
    return ++erased!=stopAt;
}
int WriteFlash_with64word(u32 address,u8 *data,u32 size) {
    if(address!=First_game_address || erased!=1 || size!=0x20000 ||
       memcmp(data,(void*)FlashBase_S98,size)) badWrite=1;
    programmed++;
    return 1;
}

static u32 nativeTest(void) {
    int stuck=*(vu16*)(FlashBase_S98+0x3fffe)!=0xffff;
    mode=0;
    for(unsigned i=0;i<3;i++) {
        writes=erased=programmed=0;
        stopAt=i==1 ? 2 : 0;
        verify=i!=2;
        int fail=stopAt || (verify && stuck);
        u32 code=Loadfile2NOR("GAME.GBA",0,0,0);
        if(code!=(fail?4:0) || writes!=(fail?0:13) || badWrite) return __LINE__;
        if(erased!=2 || programmed!=1 || pNorFS[0].filesize!=0x40000) return __LINE__;
    }
    if(stuck) return 0;
    // Interrupt the first and last erase. The catalog must already be
    // committed before either failure. Retry even with an empty catalog.
    formatting=1;
    for(unsigned i=0;i<3;i++) {
        writes=erased=notices=0;
        stopAt=i==0 ? 1 : i==1 ? NOR_FAT_SIZE : 0;
        if(!Check_NOR_flash() || game_total_NOR) return __LINE__;
        if(stopAt) {
            if(FormatNor() || notices!=1) return __LINE__;
        } else {
            // Exercise both the cancel path and the separately confirmed empty-cart retry.
            irqInit();
            irqEnable(IRQ_VBLANK);
            REG_IME=1;
            retryKeys=2;cancelRetry=1;
            bzSpace();
            if(retryKeys || erased || writes || notices) return __LINE__;
            retryKeys=2;cancelRetry=0;
            bzSpace();
            if(retryKeys || notices) return __LINE__;
        }
        if(badWrite) return __LINE__;
        if(erased!=(stopAt ? stopAt : NOR_FAT_SIZE)) return __LINE__;
    }
    return 0;
}

static u32 commitTest(void) {
    testing=1;mode=0xffff;
    u16 word=0x5a5a;
    if(FlashReady(&word,0) || !FlashReady(&word,0x5a5a))return __LINE__;
    memset(pNorFS,0,sizeof pNorFS);
    pNorFS[4].rompage=64;
    pNorFS[4].savemode=0x31;
    for(failAt=1;failAt<=3;failAt++){
        writes=0;mode=0xffff;
        if(CommitCatalog() || writes!=(failAt==1?1:failAt==2?12:123))return __LINE__;
    }
    failAt=0;
    if(!CommitCatalog() || mode!=0x31)return __LINE__;
    pNorFS[4].reserved1=2;
    if(!CommitCatalog() || mode!=0x10)return __LINE__;
    pNorFS[4].rompage=66;
    if(!CommitCatalog() || mode || badWrite)return __LINE__;
    return 0;
}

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
    pReadCache[0x1ffff]=0;
    if(PlanNorPatch(pReadCache,0x2000000,0x11,&bytes)) return __LINE__;
    memset(pReadCache,0x46,0x20000);
    if(PlanNorPatch(pReadCache,0x2000000,0x11,&bytes)) return __LINE__;
    memset(pReadCache,0xff,0x20000);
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
    for(unsigned block=0;block<2;block++) {
        for(int i=64;i<144;i++) words[i]=i&1?0x03007ffc:0x03fffffc;
        PatchInternal(words,0x20000,block*0x20000);
        for(int i=64;i<144;i++) if(words[i]!=0x03007ff4) return __LINE__;
    }
    // Table-based patches require file preflight, covered by test_addon.py.
    words[0xac/4]=0;
    words[0] = 0xea00002e;
    PatchInternal(words, 0x20000, 0);
    GBApatch_NOR(words, 0x20000, 0);
    if (words[0] != 0xea007ffe) return __LINE__;
    memset(pReadCache, 0xff, 0x20000);
    GBApatch_NOR(words, 0x20000, 0x20000);
    if (memcmp(pReadCache, (void *)CHEAT_ReplaceIRQ_start, 4) ||
        pReadCache[bytes - 0x20000] != 0xff) return __LINE__;
    for(int flags=1;flags<4;flags++){
        gl_reset_on=flags&1;
        gl_cheat_on=flags>>1;
        GBApatch_NOR(words,0x20000,0x20000);
        if(*(u32*)(pReadCache+((u8*)Hook_flags-(u8*)CHEAT_ReplaceIRQ_start))!=flags) return __LINE__;
    }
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
    memset(pReadCache,0x5a,0x20000);
    u32 valid = Check_NOR_flash();
    if(writes) for (;;) {}
    for(unsigned i=0;i<0x20000;i++) if(pReadCache[i]!=0x5a) for (;;) {}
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
    memcpy(pReadCache,(void*)FlashBase_S98,0x20000);
    result[5] = bzCompareBlock(0x800000,pReadCache);
    pReadCache[0x1fffe]=0;
    result[6] = bzCompareBlock(0x800000,pReadCache);
    result[7] = patchTest();
    if(bzOwnsFram(game_total_NOR) || bzOwnsFram(1))for(;;){}
    result[8] = bzOwnsFram(0);
    if(!valid) {
        failAt=*(vu16*)0x081fff00;
        result[9]=RepairCatalog();
        result[10]=writes;
    } else result[9]=result[10]=0;
    result[12]=mode;
    result[13]=committedMap;
    result[14]=committedSum;
    result[15]=crc32(NOR_FAT_buffer,NOR_FAT_SIZE);
    result[16]=allocatorTest();
    result[11]=commitTest();
    result[17]=valid && !result[2] ? nativeTest() : 0;
    result[0] = 0x54455354;
    for (;;) {}
}
