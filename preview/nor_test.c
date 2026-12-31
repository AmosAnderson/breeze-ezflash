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

// Drive the production status loop with scripted halfwords. No commands
// reach the cartridge. Once the trace runs out, repeat the final value.
static const u16 *samples;
static unsigned remaining,polls;
static vu16 fakeWord;
u16 testFlashRead(vu16 *word) {
    polls++;
    if(word!=&fakeWord) return 0;
    u16 value=*samples;
    if(remaining>1) { samples++; remaining--; }
    return value;
}

static int pollCase(NorOperation op,u16 expected,int success,NorReason reason,
                    const u16 *trace,unsigned length) {
    norFailure.operation=NOR_NONE;
    samples=trace;
    remaining=length;
    polls=0;
    int ok=FlashReady(&fakeWord,expected,op,0x410003e);
    if(ok!=success || polls<length || polls>40) return 0;
    if(ok) return norFailure.operation==NOR_NONE;
    return norFailure.operation==op && norFailure.offset==0x410003e &&
           norFailure.expected==expected && norFailure.observed==trace[length-1] &&
           norFailure.reason==reason;
}

static u32 flashTest(void) {
    // Repeated busy reads are possible. DQ7 may change before all bits
    // settle. Neither case should turn into an early write failure.
    const u16 busy[]={0,0,0x40,0x80,0xffff,0xffff};
    const u16 race[]={0,0x60,0x20,0xffff,0xffff,0xffff};
    const u16 held[]={0x20,0x20,0x20,0xffff,0xffff,0xffff};
    const u16 buffer[]={0x80,0xc0,0,0x1234,0x1234};
    const u16 word[]={0x02,0x02,0x02,0xabff,0xabff,0xabff};
    const u16 limit[]={0x20,0x60,0x20,0x60,0x20};
    const u16 abort[]={2,0x42,2,0x42,2};
    const u16 wrong[]={0xffff,0xfffe,0xfffe};
    const u16 stuck[]={0};
    const u16 stable[]={0x5a5a,0x5a5a,0x5a5a};
    #define CHECK_TRACE(op,data,ok,why,seq) \
        if(!pollCase(op,data,ok,why,seq,sizeof(seq)/sizeof(u16))) return __LINE__
    CHECK_TRACE(NOR_WORD,0,0,NOR_MISMATCH,stable);
    CHECK_TRACE(NOR_WORD,0x5a5a,1,0,stable);
    CHECK_TRACE(NOR_ERASE,0xffff,1,0,busy);
    CHECK_TRACE(NOR_ERASE,0xffff,1,0,race);
    CHECK_TRACE(NOR_ERASE,0xffff,1,0,held);
    CHECK_TRACE(NOR_BUFFER,0x1234,1,0,buffer);
    CHECK_TRACE(NOR_WORD,0xabff,1,0,word);
    CHECK_TRACE(NOR_ERASE,0xffff,0,NOR_LIMIT,limit);
    CHECK_TRACE(NOR_BUFFER,0xffff,0,NOR_ABORT,abort);
    CHECK_TRACE(NOR_BUFFER,0xffff,0,NOR_MISMATCH,wrong);
    CHECK_TRACE(NOR_ERASE,0xffff,0,NOR_TIMEOUT,stuck);
    #undef CHECK_TRACE
    return 0;
}

// The ROM test supplies immutable flash snapshots and records any repair
// writes in RAM. Failures must stop before touching the next sector.
static unsigned writes,mode,failAt,badWrite;
static u32 committedMap,committedSum;
static u32 recoveredCRC;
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
    u32 *refs=footer+2;
    if(recoveredCRC && (refs[2]!=recoveredCRC || (refs[961]&3)!=3))badWrite=1;
    if(n!=sizeof pNorFS+8+3972 ||
       (refs[992]!=0xffffffff && (refs[0]!=footer[0] ||
        refs[992]!=0x31525a42 || refs[991]!=crc32((u8*)refs,3964))) ||
       footer[0]!=crc32((u8*)data,sizeof pNorFS) ||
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

// mGBA exposes one fixed ROM window. Observe the actual map/restore
// sequence and perturb the first sample before the second pass.
static int scanning,wrongBank;
static unsigned maps,firstPage,flipPages,cancelAt,expectedIme,activePage;
extern u32 gl_currentpage;
extern void __real_SetRompage_MODE(u16,u16);
void __wrap_SetRompage_MODE(u16 bank,u16 mode) {
    if(!scanning) { __real_SetRompage_MODE(bank,mode); return; }
    unsigned page=firstPage+activePage;
    u16 expected=gl_currentpage+((maps&1)?0:(page>>6)<<12);
    if(REG_IME || mode!=SYSTEM_MODE_OS || bank!=expected)wrongBank=1;
    if(maps%4==2 && (flipPages & (1u<<(maps/4)))) {
        pReadCache[0x1fffd]^=0x42;
        pReadCache[0x1ffff]^=1;
    }
    maps++;
}
static int stopScan(const NorReadReport *r) {
    if(REG_IME!=expectedIme || maps%4)wrongBank=1;
    activePage=r->checked;
    return r->checked==cancelAt;
}
static u32 scanTest(void) {
    NorReadReport r;
    NorFailure before=norFailure;
    unsigned previous=writes,eraseCount=erased,programCount=programmed;
    game_total_NOR=2;
    strcpy(pNorFS[0].filename,"Same.gba");
    strcpy(pNorFS[1].filename,"Same.gba");
    pNorFS[0].rompage=64;
    pNorFS[0].filesize=0x40000;
    scanning=1;
    nor_error="Bad catalog";
    if(CheckNorReads(0,&r,stopScan,NULL,NULL)!=READ_INVALID)return __LINE__;
    nor_error=NULL;
    if(CheckNorReads(2,&r,stopScan,NULL,NULL)!=READ_INVALID)return __LINE__;
    const u32 invalid[][2]={{62,0x40000},{65,0x40000},{64,0},{64,0x20000},
        {1022,0x80000},{0x8040,0x40000},{64,0xfffc0000}};
    for(unsigned i=0;i<sizeof invalid/sizeof *invalid;i++) {
        pNorFS[1].rompage=invalid[i][0];
        pNorFS[1].filesize=invalid[i][1];
        if(CheckNorReads(1,&r,stopScan,NULL,NULL)!=READ_INVALID || maps || r.checked)return __LINE__;
    }
    u16 saved=REG_IME;
    // First allocation, cross 8 MiB, final allocation and partial check.
    const unsigned cases[][4]={{64,2,0,2},{126,4,10,4},{1022,2,6,2},{64,2,1,1}};
    for(unsigned i=0;i<4;i++) {
        maps=0;
        firstPage=pNorFS[1].rompage=cases[i][0];
        pNorFS[1].filesize=cases[i][1]<<17;
        flipPages=cases[i][2];
        cancelAt=cases[i][3];
        expectedIme=i&1;
        REG_IME=expectedIme;
        NorReadStatus result=CheckNorReads(i?1:0,&r,stopScan,NULL,NULL);
        if(result!=(i==3?READ_CANCELLED:READ_COMPLETE) || wrongBank ||
           REG_IME!=expectedIme || maps!=4*(cancelAt+r.different) || r.checked!=cancelAt ||
           r.repeated!=(i==2) ||
           r.total!=cases[i][1] || r.different!=(i==1?2:!!flipPages))return __LINE__;
        if(flipPages && (r.firstAddress!=((firstPage+(i!=3))<<17)+0x1fffd ||
                         (r.firstValue^r.secondValue)!=0x42))return __LINE__;
    }
    maps=flipPages=0;
    cancelAt=2;
    u32 sums[]={crc32((u8*)FlashBase_S98,0x20000),crc32((u8*)FlashBase_S98+0x20000,0x20000)^1};
    u8 map[2]={0};
    if(CheckNorReads(0,&r,stopScan,sums,map)!=READ_COMPLETE || maps!=12 ||
       r.different || r.mismatched!=1 || r.repeated!=1 || r.firstMismatch!=0x820000 ||
       r.expected!=sums[1] || r.observed!=(sums[1]^1) || wrongBank ||
       map[0]!=(PAGE_READ|PAGE_VERIFIED) ||
       map[1]!=(PAGE_READ|PAGE_VERIFIED|PAGE_MISMATCH|RETRY_MISMATCH))return __LINE__;
    // Alternate a stable, wrong page and an unstable pair whose first
    // sample matches the reference. Each type must survive either order.
    memcpy(pReadCache,(void*)FlashBase_S98,0x20000);
    pReadCache[0x1fffd]^=0x42;
    pReadCache[0x1ffff]^=1;
    sums[0]=crc32(pReadCache,0x20000);
    sums[1]^=1;
    for(unsigned second=0;second<2;second++) {
        maps=0;
        flipPages=1u<<second;
        unsigned flags=second?(PAGE_MISMATCH|RETRY_DIFFERENT):(PAGE_DIFFERENT|RETRY_MISMATCH);
        if(CheckNorReads(0,&r,stopScan,sums,map)!=READ_COMPLETE || maps!=12 ||
           r.mismatched!=1 || r.different!=1 || r.repeated!=1 || r.firstMismatch!=0x800000 ||
           r.expected!=sums[0] || r.observed!=crc32((u8*)FlashBase_S98,0x20000) ||
           r.firstAddress!=0x81fffd || map[0]!=(PAGE_READ|PAGE_VERIFIED|flags) ||
           map[1]!=(PAGE_READ|PAGE_VERIFIED) || wrongBank)return __LINE__;
    }
    REG_IME=saved;
    scanning=0;
    if(previous!=writes || erased!=eraseCount || programmed!=programCount ||
       memcmp(&before,&norFailure,sizeof before))return __LINE__;
    return 0;
}

static u32 nativeTest(void) {
    int stuck=*(vu16*)(FlashBase_S98+0x3fffe)!=0xffff;
    mode=0;
    if(Loadfile2NOR("GAME.GBA",0,0,0xff)!=1 ||
       Loadfile2NOR("GAME.GB",0,0,0)!=1 ||
       Loadfile2NOR("GAME.GBA",0,2,0)!=1)return __LINE__;
    for(unsigned i=0;i<3;i++) {
        writes=erased=programmed=0;
        stopAt=i==1 ? 2 : 0;
        verify=i!=2;
        int fail=stopAt || (verify && stuck);
        u32 code=Loadfile2NOR("GAME.GBA",0,0,0);
        if(code!=(fail?4:0) || writes!=(fail?0:13) || badWrite) return __LINE__;
        if(erased!=2 || programmed!=1 || pNorFS[0].filesize!=0x40000) return __LINE__;
        if(!fail) {
            game_total_NOR=1;
            const u32 *ref=NorReference(0);
            memset(pReadCache,0xff,0x20000);
            if(!ref || ref[0]!=crc32((u8*)FlashBase_S98,0x20000) ||
               ref[1]!=crc32(pReadCache,0x20000))return __LINE__;
            // A replacement at the same address cannot inherit these CRCs.
            memset(NOR_FAT_buffer,0,NOR_FAT_SIZE);
            memset(pNorFS,0,sizeof pNorFS);
            if(!CommitCatalog())return __LINE__;
            pNorFS[0].rompage=64;
            pNorFS[0].filesize=0x40000;
            if(NorReference(0))return __LINE__;
            game_total_NOR=0;
        }
        if(!i && stuck) {
            if(norFailure.operation!=NOR_VERIFY || norFailure.offset!=First_game_address+0x3fffe ||
               norFailure.expected!=0xffff || norFailure.observed!=0x7fff) return __LINE__;
        } else if(norFailure.operation!=NOR_NONE) return __LINE__;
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
    const u32 *ref=NorReference(0);
    result[20]=ref?ref[1]:0;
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
    if(result[20]) {
        // A later installation reuses the mirror scratch area. Both writes
        // must still include the original game's recovered checksum.
        recoveredCRC=result[20];
        pNorFS[1]=pNorFS[0];
        strcpy(pNorFS[1].filename,"Next.gba");
        pNorFS[1].rompage=result[3]>>17;
        NorInstallPage(0);
        NorInstallPage(0x20000);
        NorFinishReference(1);
        if(!CommitCatalog() || writes!=13 || badWrite) {
            result[11]=__LINE__;
            result[0]=0x54455354;
            for(;;){}
        }
        writes=recoveredCRC=0;
    }
    result[16]=allocatorTest();
    result[11]=commitTest();
    result[17]=valid && !result[2] ? nativeTest() : 0;
    result[18]=flashTest();
    result[19]=valid && !result[2] ? scanTest() : 0;
    result[0] = 0x54455354;
    for (;;) {}
}
