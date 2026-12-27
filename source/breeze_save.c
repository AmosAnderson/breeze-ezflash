#include <gba.h>
#include <stdio.h>
#include <string.h>
#include "ezkernel.h"
#include "Ezcard_OP.h"
#include "breeze.h"
#include "draw.h"

extern u16 gl_auto_save_sel, SAV_info_buffer[];
#define LIMIT 131072
#define ARCHIVE "/SAVER/Breeze"
#define LIVE "/SAVER/"

static int valid(const char *s) {
    size_t n=strnlen(s,102);
    if(n<=4 || n>100 || (strcasecmp(s+n-4,".sav") && strcasecmp(s+n-4,".esv"))) return 0;
    // FatFs treats controls as terminators. A CP936 trail byte can be a backslash.
    for(size_t i=0;i<n-4;i++) {
        unsigned c=(u8)s[i];
        if(c>=0x81 && c<=0xfe) {
            if(++i>=n-4) return 0;
            c=(c<<8)|(u8)s[i];
        }
        if(c>=128) c=ff_oem2uni(c,FF_CODE_PAGE);
        if(c<32 || (c<128 && strchr("/\\:*?\"<>|\x7f",c))) return 0;
    }
    return 1;
}
int bzSaveName(char *s,const char *game) {
    size_t n=strnlen(game,100);
    if(n<4 || n>=100) return 0;
    strcpy(s,game);
    char *ext=strrchr(s,'.');
    if (!ext || ext==s) return 0;
    if (!strcasecmp(ext,".gba")) strcpy(ext,".sav");
    else if (!strcasecmp(ext,".gb") || !strcasecmp(ext,".gbc") || !strcasecmp(ext,".nes")
#ifdef BREEZE_S8
             || !strcasecmp(ext,".gg") || !strcasecmp(ext,".sms")
#ifdef BREEZE_LYNX
             || !strcasecmp(ext,".lnx")
#endif
#endif
    ) {
        if (n>96) return 0;
        strcpy(s+n,".esv");
    }
    else return 0;
    return valid(s);
}

static int directory(const char *path) {
    FRESULT r=f_mkdir(path);
    return r==FR_OK || r==FR_EXIST;
}
static int setup(void) {
    return directory("/SAVER") && directory(ARCHIVE) && directory(ARCHIVE "/New") &&
        directory(ARCHIVE "/1") && directory(ARCHIVE "/2") && directory(ARCHIVE "/3");
}
static int exists(const char *p) {
    FRESULT r=f_stat(p,NULL);
    return r==FR_OK ? 1 : (r==FR_NO_FILE || r==FR_NO_PATH ? 0 : -1);
}
static int sizeOK(u32 size) {
    return size && size<=LIMIT && !(size&511);
}
// Always reopen and compare the full staged file before rotating the live one.
enum TransferMode { LOAD_BYTES, COMPARE_BYTES, CHECK_BLANK };
static int transfer(const char *p,u32 n,enum TransferMode mode,int *blank) {
    FIL f;
    u8 sector[512] __attribute__((aligned(4)));
    if(f_open(&f,p,FA_READ)!=FR_OK) return 0;
    int ok=f_size(&f)==n && sizeOK(n);
    u8 all=255,any=0;
    for(u32 i=0;ok && i<n;i+=512) {
        UINT got;
        ok=f_read(&f,sector,512,&got)==FR_OK && got==512;
        if(!ok) break;
        if(mode==COMPARE_BYTES) ok=!memcmp(pReadCache+i,sector,512);
        else if(mode==LOAD_BYTES) memcpy(pReadCache+i,sector,512);
        if(blank) for(int j=0;j<512;j++){all&=sector[j]; any|=sector[j];}
    }
    if(blank) *blank=(all==255 || !any);
    return f_close(&f)==FR_OK && ok;
}
static u32 length(const char *path) {
    FILINFO st;
    return f_stat(path,&st)==FR_OK && st.fsize<=LIMIT ? (u32)st.fsize : 0;
}
static int removeOld(const char *path) {
    int r=exists(path);
    return !r || (r==1 && f_unlink(path)==FR_OK);
}
static int moveIfPresent(const char *src,const char *dst) {
    int r=exists(src);
    return !r || (r==1 && f_rename(src,dst)==FR_OK);
}
static void paths(char p[][132],const char *s) {
    sprintf(p[0],LIVE "%s",s);
    for(int i=1;i<=3;i++) sprintf(p[i],ARCHIVE "/%d/%s",i,s);
    sprintf(p[4],ARCHIVE "/New/%s",s);
}
// A first write can leave a partial file with no committed save to fall back to.
// Keep it for inspection without installing it or replacing another interruption.
static int keepInterrupted(const char *stage,const char *s) {
    FILINFO info;
    FRESULT r=f_stat(stage,&info);
    if(r!=FR_OK) return r==FR_NO_FILE || r==FR_NO_PATH;
    if((info.fattrib&AM_DIR) || !directory(ARCHIVE "/Interrupted")) return 0;
    char dst[132];
    for(unsigned i=0;i<1000;i++) {
        if(i) sprintf(dst,ARCHIVE "/Interrupted/%s.%u",s,i);
        else sprintf(dst,ARCHIVE "/Interrupted/%s",s);
        FRESULT moved=f_rename(stage,dst);
        if(moved!=FR_EXIST) return moved==FR_OK;
    }
    return 0;
}
int bzRecover(const char *s) {
    if(!valid(s)) return 0;
    char p[5][132];
    paths(p,s);
    int live=exists(p[0]);
    if(live) return live==1;
    // After an interrupted rename, prefer the last committed copy.
    int old=exists(p[1]);
    if(old<0 || !keepInterrupted(p[4],s)) return 0;
    return !old || (sizeOK(length(p[1])) && f_rename(p[1],p[0])==FR_OK);
}
enum SaveIntent { BACKUP, CREATE, RESTORE };
static int commit(const char *s,u32 n,enum SaveIntent intent) {
    int creating=intent==CREATE;
    if(!valid(s) || !sizeOK(n) || !setup()) return 0;
    char p[5][132];
    paths(p,s);
    int live=exists(p[0]);
    if(live<0 || (creating && live)) return 0;
    if(live) {
        if(length(p[0])!=n) return 0;
        int blank;
        int same=transfer(p[0],n,COMPARE_BYTES,NULL);
        if(same) return 1;
        // Distinguish a mismatch from a read error and reject erased SRAM.
        if(!transfer(p[0],n,CHECK_BLANK,&blank)) return 0;
        u32 j=0;
        while(j<n && pReadCache[j]==pReadCache[0]) ++j;
        if(intent==BACKUP && !blank && j==n && (pReadCache[0]==0 || pReadCache[0]==255)) return 0;
    }
    if(live ? !removeOld(p[4]) : !keepInterrupted(p[4],s)) return 0;
    FIL f;
    if(f_open(&f,p[4],FA_CREATE_NEW|FA_WRITE)!=FR_OK) return 0;
    int ok=1;
    for(u32 i=0;i<n && ok;i+=2048) {
        UINT want=n-i>2048 ? 2048 : n-i, done;
        ok=f_write(&f,pReadCache+i,want,&done)==FR_OK && done==want;
    }
    if(ok) ok=f_sync(&f)==FR_OK;
    if(f_close(&f)!=FR_OK) return 0;
    if(!ok) {
        // Free a known partial blank on a full card. Other failures may hold progress.
        if(creating) f_unlink(p[4]);
        return 0;
    }
    if(!transfer(p[4],n,COMPARE_BYTES,NULL)) return 0;
    if(live && (!removeOld(p[3]) || !moveIfPresent(p[2],p[3]) ||
        !moveIfPresent(p[1],p[2]) || f_rename(p[0],p[1])!=FR_OK)) return 0;
    if(f_rename(p[4],p[0])==FR_OK) return 1;
    if(live) f_rename(p[1],p[0]);
    return 0;
}
int bzCreate(const char *s,u32 n) {
    if(!n) return 1;
    if(!sizeOK(n)) return 0;
    memset(pReadCache,255,n);
    return commit(s,n,CREATE);
}
int bzBackup(const char *s,u32 n) {
    if(!sizeOK(n) || !bzRecover(s)) return 0;
    SetRampage(0);
    ReadSram(SRAMSaver,pReadCache,n>65536 ? 65536 : n);
    if(n>65536) {
        SetRampage(0x10);
        ReadSram(SRAMSaver,pReadCache+65536,n-65536);
        SetRampage(0);
    }
    return commit(s,n,BACKUP);
}
// An old shared file has no owner ID. Copy only on explicit consent.
int bzPrepareSave(const char *s,const char *game) {
    if(!bzRecover(s)) { bzNotice("Save recovery failed","Check the microSD card"); return 0; }
    const char *ext=strrchr(game,'.');
    if(!ext || (strcasecmp(ext,".gb") && strcasecmp(ext,".gbc") && strcasecmp(ext,".nes"))) return 1;
    char live[132],legacy[132];
    sprintf(live,LIVE "%s",s);
    int current=exists(live);
    if(current<0) { bzNotice("Cannot check save",s); return 0; }
    if(current) return 1;
    sprintf(legacy,LIVE "%.*s.esv",(int)(ext-game),game);
    int old=exists(legacy);
    if(old<0) { bzNotice("Cannot check old save",legacy); return 0; }
    if(!old) return 1;
    char question[38];
    sprintf(question,"Copy old .esv for %s game?",ext+1);
    if(!bzConfirm(question,game))
        return bzConfirm("Use a new save instead?","B cancels. Old file stays.");
    if(!transfer(legacy,65536,LOAD_BYTES,NULL) || !commit(s,65536,CREATE)) {
        bzNotice("Cannot copy legacy save","Expected 65536 bytes");
        return 0;
    }
    return 1;
}
int bzLoad(const char *s,u32 n) {
    if(!bzRecover(s)) return 0;
    char live[132];
    sprintf(live,LIVE "%s",s);
    if(!sizeOK(n) || !transfer(live,n,LOAD_BYTES,NULL)) return 0;
    Bank_Switching(0);
    SetRampage(0);
    WriteSram(SRAMSaver,pReadCache,n>65536 ? 65536 : n);
    if(n>65536) {
        SetRampage(0x10);
        WriteSram(SRAMSaver,pReadCache+65536,n-65536);
        SetRampage(0);
    }
    return 1;
}
int bzRestoreSlot(const char *s,int slot) {
    if(!valid(s) || slot<1 || slot>3)return 0;
    char p[5][132];
    paths(p,s);
    u32 n=length(p[slot]);
    return sizeOK(n) && transfer(p[slot],n,LOAD_BYTES,NULL) && commit(s,n,RESTORE);
}
void bzSaveRestore(const char *game) {
    char s[104],p[5][132];
    if(!bzSaveName(s,game)) { bzNotice("Choose a game","No save name available"); return; }
    paths(p,s);
    int row=1;
    for(;;) {
        Clear(0,0,240,160,BZ_BG,1);
        Clear(8,28,224,104,BZ_PANEL,1);
        Clear(8,28,224,2,bzAccent,1);
        bzText("RESTORE SAVE",18,35,bzAccent);
        DrawHZText12(s,33,18,50,BZ_INK,1);
        for(int i=1;i<=3;i++){
            char line[36];
            u32 n=bzDemo ? 32768 : length(p[i]);
            if(n) sprintf(line,"Backup %d   %6lu bytes",i,n);
            else sprintf(line,"Backup %d   Empty",i);
            bzText(line,18,54+14*i,row==i?bzAccent:BZ_MUTED);
        }
        bzText("A  Restore       B  Cancel",18,113,BZ_INK);
        unsigned k;
        do { VBlankIntrWait();scanKeys();k=keysDown(); } while(!k);
        if(k&KEY_B) return;
        if((k&KEY_DOWN)&&row<3)row++;
        if((k&KEY_UP)&&row>1)row--;
        if(k&KEY_A) {
            if(bzDemo) { bzNotice("Preview only","No save data changed"); return; }
            u32 n=length(p[row]);
            if(!sizeOK(n)) continue;
            int blank;
            if(!transfer(p[row],n,CHECK_BLANK,&blank)) { bzNotice("Cannot read backup",s); continue; }
            if(!bzConfirm(blank?"Restore a blank save?":"Restore this backup?","Current save moves to slot 1")) continue;
            int ok=bzRestoreSlot(s,row);
            bzNotice(ok?"Backup restored":"Restore failed",ok?"Ready to play":"Check the card and save size");
            return;
        }
    }
}
void bzPending(void) {
    if(Read_sav_info(0)!=0x11) return;
    u32 n=(u32)Read_sav_info(1)<<9;
    u16 raw[52]={0};
    for(int i=0;i<51;i++) raw[i]=Read_sav_info(i+2);
    char *file=(char*)raw;
    if(!gl_auto_save_sel && !bzConfirm("Back up save?",file)) {
        if(bzConfirm("Discard unsaved progress?","A discards   B returns to backup")) goto done;
    }
    for(;;) {
        bzStatus("Checking save...");
        if(bzBackup(file,n)) break;
        bzNotice("Save not replaced","B: options   Pending save kept");
        if(bzConfirm("Retry backup?","A retries   B shows more options")) continue;
        if(bzConfirm("Discard unsaved progress?","Only if you accept losing it")) break;
    }
done:
    memset(SAV_info_buffer,0,512);
    while(!Save_sav_info(SAV_info_buffer,512))
        bzNotice("Save marker clear failed","B retries. Check cartridge.");
}
