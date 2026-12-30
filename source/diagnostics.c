#include <gba.h>
#include <stdio.h>
#include <string.h>
#include "ezkernel.h"
#include "NORflash_OP.h"
#include "Ezcard_OP.h"
#include "GBApatch.h"
#include "breeze.h"
#include "draw.h"

// pReadCache is occupied for the full duration of each pair of reads.
// Keep only the latest scan, and reuse its scratch page for export afterwards.
static struct {
    NorReadReport games[MAX_NOR];
    u8 map[NOR_FAT_SIZE];
    u32 sd[512];
    unsigned first,count,planned,pages,checked,issues;
    int stopped;
    const char *path;
} scan EWRAM_BSS;

static void panel(void) {
    Clear(0,0,240,160,BZ_BG,1);
    Clear(8,8,224,144,BZ_PANEL,1);
    Clear(8,8,224,2,bzAccent,1);
}

static int progress(const NorReadReport *r) {
    char msg[36];
    unsigned width=204*r->checked/r->total;
    snprintf(msg,sizeof msg,"%lu / %lu pages checked",r->checked,r->total);
    Clear(18,56,204,15,BZ_PANEL,1);
    bzText(msg,18,57,BZ_INK);
    Clear(18,76,204,4,BZ_BG,1);
    if(width)Clear(18,76,width,4,bzAccent,1);
    VBlankIntrWait();
    scanKeys();
    return keysDown()&KEY_B;
}

// Reproduce clean installation in page order. The compatibility patches
// use GAMECODE and can carry a marker forward from an earlier page.
static int sourcePages(unsigned index,const char *path) {
    FIL file;
    FM_NOR_FS *game=&pNorFS[index];
    if(game->reserved1 || game->have_patch || f_open(&file,path,FA_READ)!=FR_OK)return 0;
    u32 size=f_size(&file);
    int ok=f_size(&file)<=0x4000000 && size>=0xc0 &&
           ((size+0x3ffff)&~0x3ffffu)==game->filesize;
    u8 old[4];
    memcpy(old,GAMECODE,4);
    NorReadReport r={.total=game->filesize>>17};
    for(;ok && r.checked<r.total;r.checked++) {
        if(progress(&r)){ok=-1;break;}
        u32 offset=r.checked<<17;
        UINT want=offset<size?size-offset:0;
        if(want>MAX_pReadCache_size)want=MAX_pReadCache_size;
        for(UINT pos=0;pos<want;) {
            if(!(REG_KEYINPUT&KEY_B)){ok=-1;break;}
            UINT got,n=want-pos;
            if(n>4096)n=4096;
            if(f_read(&file,pReadCache+pos,n,&got)!=FR_OK || got!=n){ok=0;break;}
            pos+=n;
        }
        if(ok!=1)break;
        memset(pReadCache+want,0xff,MAX_pReadCache_size-want);
        if(!offset) {
            if(memcmp(pReadCache+0xa0,game->gamename,16)){ok=0;break;}
            memcpy(GAMECODE,pReadCache+0xac,4);
        }
        if(want)GBApatch_Cleanrom_NOR((u32*)pReadCache,offset);
        if(!scanPageCRC(&scan.sd[r.checked])){ok=-1;break;}
    }
    memcpy(GAMECODE,old,4);
    return f_close(&file)==FR_OK?ok:0;
}

static const char *reference(unsigned slot) {
    return scan.path?"SD file":NorReference(slot)?"Install CRC":"Reads only";
}

// Bound the report to half a page so the other half can verify the file.
static int makeReport(void) {
    int used=0;
    const int cap=MAX_pReadCache_size/2;
#define APPEND(...) do { int n=snprintf((char*)pReadCache+used,cap-used,__VA_ARGS__); \
    if(n<0 || n>=cap-used)return 0; used+=n; } while(0)
    APPEND("%s FW%u NOR diagnostics\r\n%s  games started %u/%u  pages %u/%u  issues %u\r\n",
           BZ_VERSION,Read_FPGA_ver()&255,scan.stopped?"Cancelled":"Complete",
           scan.count,scan.planned,scan.checked,scan.pages,scan.issues);
    if(scan.path)APPEND("SD source %s\r\n",scan.path);
    for(unsigned i=0;i<scan.count;i++) {
        unsigned slot=scan.first+i;
        const NorReadReport *r=&scan.games[i];
        APPEND("\r\n%08lX %s [%s]\r\nPages %lu/%lu  unstable %lu  CRC mismatches %lu  repeated %lu\r\n",
               (u32)pNorFS[slot].rompage<<17,pNorFS[slot].filename,reference(slot),
               r->checked,r->total,r->different,r->mismatched,r->repeated);
        if(r->different)APPEND("First byte %08lX  %02X / %02X\r\n",r->firstAddress,r->firstValue,r->secondValue);
        if(r->mismatched)APPEND("First page %08lX  expected %08lX  read %08lX\r\n",
                               r->firstMismatch,r->expected,r->observed);
    }
    APPEND("\r\n128 KiB page addresses  R=reads differed C=CRC mismatch -=no flag\r\n"
           "Address  First Retry\r\n");
    for(unsigned p=0;p<NOR_FAT_SIZE;p++) {
        unsigned f=scan.map[p];
        if(f&(PAGE_DIFFERENT|PAGE_MISMATCH))
            APPEND("%08lX  %c%c    %c%c\r\n",First_game_address+(p<<17),f&PAGE_DIFFERENT?'R':'-',
                   f&PAGE_MISMATCH?'C':'-',f&RETRY_DIFFERENT?'R':'-',f&RETRY_MISMATCH?'C':'-');
    }
    APPEND("End of report\r\n");
#undef APPEND
    return used;
}

static int saveReport(char *path) {
    UINT size=makeReport(),done;
    if(!size)return 0;
    FRESULT result=f_mkdir("/BREEZE");
    if(result!=FR_OK && result!=FR_EXIST)return 0;
    FIL file;
    for(unsigned i=1;i<=999;i++) {
        snprintf(path,32,"/BREEZE/NOR%03u.TXT",i);
        result=f_open(&file,path,FA_WRITE|FA_CREATE_NEW);
        if(result==FR_EXIST)continue;
        if(result!=FR_OK)return 0;
        int ok=f_write(&file,pReadCache,size,&done)==FR_OK && done==size;
        if(f_close(&file)!=FR_OK || !ok || f_open(&file,path,FA_READ)!=FR_OK)return 0;
        u8 *copy=pReadCache+MAX_pReadCache_size/2;
        ok=f_size(&file)==size && f_read(&file,copy,size,&done)==FR_OK &&
           done==size && !memcmp(copy,pReadCache,size);
        return f_close(&file)==FR_OK && ok;
    }
    return 0;
}

static void drawMap(void) {
    char msg[38];
    panel();
    bzText(scan.stopped?"NOR MAP   /   CANCELLED":"NOR MAP   /   128 KiB PER CELL",18,15,bzAccent);
    snprintf(msg,sizeof msg,"%u/%u pages   %u games flagged",scan.checked,scan.pages,scan.issues);
    bzText(msg,18,31,BZ_INK);
    for(unsigned p=0;p<NOR_FAT_SIZE;p++) {
        unsigned f=scan.map[p];
        u16 c=f&PAGE_REPEAT?BZ_ERR:f&(PAGE_DIFFERENT|PAGE_MISMATCH)?BZ_GOLD:
              f&PAGE_VERIFIED?bzAccent:f&PAGE_READ?BZ_INK:RGB(7,10,15);
        Clear(24+2*(p%96),49+4*(p/96),2,3,c,1);
    }
    bzText("CRC OK",18,92,bzAccent);
    bzText("Reads only",71,92,BZ_INK);
    bzText("Untested",159,92,BZ_MUTED);
    bzText("Flagged once",18,108,BZ_GOLD);
    bzText("Flagged twice",120,108,BZ_ERR);
    bzText("A  Details   Start  Save   B  Back",18,132,BZ_MUTED);
}

static void details(unsigned i) {
    char msg[40];
    unsigned slot=scan.first+i;
    NorReadReport *r=&scan.games[i];
    int stopped=r->checked!=r->total;
    int issue=r->different || r->mismatched;
    panel();
    if(scan.count>1)snprintf(msg,sizeof msg,"< %u/%u >   %s",i+1,scan.count,reference(slot));
    else snprintf(msg,sizeof msg,"CHECK READS   /   %s",bzDemo?"PREVIEW":reference(slot));
    bzText(msg,18,16,bzAccent);
    DrawHZText12(pNorFS[slot].filename,34,18,34,BZ_INK,1);
    const char *title=stopped?"Check cancelled":r->different?"Reads differed":
        r->mismatched?"CRC mismatch":scan.path?"Matches prepared SD file":
        NorReference(slot)?"Matches install CRC":"Reads consistent";
    bzText(title,18,55,issue?BZ_ERR:stopped?BZ_GOLD:bzAccent);
    if(r->mismatched)
        snprintf(msg,sizeof msg,"%lu/%lu pages  %lu CRC  %lu unstable",r->checked,r->total,r->mismatched,r->different);
    else snprintf(msg,sizeof msg,"%lu/%lu pages   %lu differed",r->checked,r->total,r->different);
    bzText(msg,18,73,BZ_INK);
    if(issue) {
        if(r->different)snprintf(msg,sizeof msg,"%08lX   Reads %02X / %02X",r->firstAddress,r->firstValue,r->secondValue);
        else snprintf(msg,sizeof msg,"First flagged page  %08lX",r->firstMismatch);
        bzText(msg,18,91,BZ_INK);
        snprintf(msg,sizeof msg,"%lu pages flagged again",r->repeated);
        bzText(msg,18,107,BZ_MUTED);
    } else if(!stopped)bzText(bzDemo?"Simulated reads":scan.path?"Clean install with padding":
        NorReference(slot)?"Includes patches and padding":"No install reference",18,97,BZ_MUTED);
    bzText("A  Map       Start  Save   B  Back",18,132,BZ_MUTED);
}

static void results(void) {
    int map=scan.planned>1;
    unsigned i=0;
    for(unsigned j=0;j<scan.count;j++)
        if(scan.games[j].different || scan.games[j].mismatched){i=j;break;}
    do { VBlankIntrWait(); scanKeys(); } while(keysHeld());
    for(;;) {
        if(map)drawMap();else details(i);
        unsigned k;
        do { VBlankIntrWait();scanKeys();k=keysDown(); } while(!k);
        if(k&KEY_B)return;
        if(k&KEY_A)map=!map;
        if(!map && (k&KEY_RIGHT))i=(i+1)%scan.count;
        if(!map && (k&KEY_LEFT))i=(i+scan.count-1)%scan.count;
        if(k&KEY_START) {
            if(bzDemo)bzNotice("Preview only","No report written");
            else if(bzConfirm("Save report to SD?","New TXT file in /BREEZE")) {
                char path[32];
                if(saveReport(path))bzNotice("Report saved",path);
                else bzNotice("Report not verified","Check SD and report file");
            }
        }
    }
}

static void runScan(unsigned first,unsigned count,const char *path) {
    if(nor_error || !count || game_total_NOR>MAX_NOR || first>=game_total_NOR ||
       count>game_total_NOR-first){bzNotice("Cannot check reads","Check the NOR catalog");return;}
    memset(&scan,0,sizeof scan);
    scan.first=first;scan.planned=count;scan.path=path;
    for(unsigned i=0;i<count;i++)scan.pages+=pNorFS[first+i].filesize>>17;
    for(unsigned i=0;i<count;i++) {
        unsigned slot=first+i;
        NorReadReport *r=&scan.games[i];
        char msg[36];
        panel();
        DrawHZText12(pNorFS[slot].filename,34,18,34,BZ_INK,1);
        bzText("B  Cancel",18,132,BZ_MUTED);
        if(path) {
            bzText("PREPARING SD FILE",18,16,bzAccent);
            int ok=sourcePages(slot,path);
            if(ok<=0){if(!ok)bzNotice("Cannot compare SD file","Check header, size and SD card");return;}
            Clear(18,16,204,14,BZ_PANEL,1);
        }
        snprintf(msg,sizeof msg,"CHECK READS   %u/%u%s",i+1,count,bzDemo?"   PREVIEW":"");
        bzText(msg,18,16,bzAccent);
        const u32 *expected=path?scan.sd:NorReference(slot);
        bzText(expected?"Read twice and compare CRC":"Read each page twice",18,94,BZ_MUTED);
        if(bzDemo) {
            r->total=pNorFS[slot].filesize>>17;
            while(r->checked<r->total && !progress(r)){
                scan.map[pNorFS[slot].rompage-(First_game_address>>17)+r->checked]=PAGE_READ;
                r->checked++;
            }
        } else if(CheckNorReads(slot,r,progress,expected,scan.map)==READ_INVALID) {
            bzNotice("Cannot check reads","Check the NOR catalog");return;
        }
        scan.count++;
        scan.checked+=r->checked;
        if(r->different || r->mismatched)scan.issues++;
        if(r->checked!=r->total){scan.stopped=1;break;}
    }
    results();
}

void bzCheckReads(u32 index) { runScan(index,1,NULL); }
void bzCheckAll(void) { runScan(0,game_total_NOR,NULL); }
void bzCheckSD(u32 index,const char *path) {
    if(bzDemo)bzNotice("Preview only","No SD file available");
    else if(bzConfirmFile("Compare clean GBA install","Selected SD file",path))runScan(index,1,path);
}
