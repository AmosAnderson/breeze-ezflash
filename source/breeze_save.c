#include <gba.h>
#include <stdio.h>
#include <string.h>
#include "ezkernel.h"
#include "Ezcard_OP.h"
#include "breeze.h"
#include "game_format.h"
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
    u32 type=bzStoredType(game);
    if(type==255)return 0;
    if(!type) strcpy(ext,".sav");
    else {
        if (n>96) return 0;
        strcpy(s+n,".esv");
    }
    return valid(s);
}

// FatFs also accepts a generated 8.3 alias. Never use an alias as a save key.
static int status(const char *path,int dir,FILINFO *st) {
    FRESULT r=f_stat(path,st);
    if(r==FR_NO_FILE || r==FR_NO_PATH) return 0;
    const char *slash=strrchr(path,'/');
    const char *leaf=slash?slash+1:path;
    if(r!=FR_OK || !!(st->fattrib&AM_DIR)!=dir || !bzNameEqual(leaf,st->fname)) return -1;
    // FatFs f_stat can echo the lookup key in fname for an 8.3 alias hit.
    // Read that entry's actual long name from its parent directory instead.
    if(!bzNameEqual(leaf,st->altname)) return 1;
    DIR d;
    char parent[32]=".";
    if(slash) {
        size_t n=slash-path+1;
        if(n>=sizeof parent) return -1;
        memcpy(parent,path,n);
        parent[n]=0;
    }
    if(f_opendir(&d,parent)!=FR_OK) return -1;
    int match=0;
    while(f_readdir(&d,st)==FR_OK && *st->fname) {
        if(bzNameEqual(leaf,st->altname)) {
            match=bzNameEqual(leaf,st->fname);
            break;
        }
    }
    return f_closedir(&d)==FR_OK && match ? 1 : -1;
}
int bzFileStatus(const char *path) {
    FILINFO st;
    return status(path,0,&st);
}
static int directory(const char *path) {
    FILINFO st;
    FRESULT r=f_mkdir(path);
    return r==FR_OK || (r==FR_EXIST && status(path,1,&st)==1);
}
static int setup(void) {
    return directory("/SAVER") && directory(ARCHIVE) && directory(ARCHIVE "/New") &&
        directory(ARCHIVE "/Previous") && directory(ARCHIVE "/1") &&
        directory(ARCHIVE "/2") && directory(ARCHIVE "/3");
}
static int sizeOK(u32 size) {
    return size && size<=LIMIT && !(size&511);
}
// Always reopen and compare the full staged file before rotating the live one.
enum TransferMode { LOAD_BYTES, COMPARE_BYTES };
enum TransferResult { IO_ERROR, IDENTICAL, DIFFERENT };
static int transfer(const char *p,u32 n,enum TransferMode mode,int *blank) {
    FIL f;
    u8 sector[512] __attribute__((aligned(4)));
    if(f_open(&f,p,FA_READ)!=FR_OK) return 0;
    int ok=f_size(&f)==n && sizeOK(n);
    int result=IDENTICAL;
    u8 all=255,any=0;
    for(u32 i=0;ok && i<n;i+=512) {
        UINT got;
        ok=f_read(&f,sector,512,&got)==FR_OK && got==512;
        if(!ok) break;
        if(mode==LOAD_BYTES) memcpy(pReadCache+i,sector,512);
        else if(memcmp(pReadCache+i,sector,512)) result=DIFFERENT;
        if(blank) for(int j=0;j<512;j++){all&=sector[j]; any|=sector[j];}
    }
    if(blank) *blank=(all==255 || !any);
    return f_close(&f)==FR_OK && ok ? result : IO_ERROR;
}
static u32 length(const char *path) {
    FILINFO st;
    return status(path,0,&st)==1 && st.fsize<=LIMIT ? (u32)st.fsize : 0;
}
enum { LIVE_FILE, SLOT1, SLOT2, SLOT3, NEW_FILE, PREVIOUS, FILE_COUNT };
typedef char SavePaths[FILE_COUNT][132];
static void paths(SavePaths p,const char *s) {
    sprintf(p[0],LIVE "%s",s);
    for(int i=1;i<=3;i++) sprintf(p[i],ARCHIVE "/%d/%s",i,s);
    sprintf(p[NEW_FILE],ARCHIVE "/New/%s",s);
    sprintf(p[PREVIOUS],ARCHIVE "/Previous/%s",s);
}
// Preflight every name before touching SRAM or changing any directory entries.
static int inspect(SavePaths p) {
    int found=0;
    DWORD starts[FILE_COUNT]={0};
    for(int i=0;i<FILE_COUNT;i++) {
        int state=bzFileStatus(p[i]);
        if(state<0) return -1;
        if(!state)continue;
        // FatFs registers the destination before removing the source. A
        // power cut in f_rename can leave two entries for the same chain.
        // Never unlink either entry or start another rotation in that state.
        FIL f;
        if(f_open(&f,p[i],FA_READ)!=FR_OK)return -1;
        starts[i]=f.obj.sclust;
        int invalid=f_size(&f) && starts[i]<2;
        if(f_close(&f)!=FR_OK || invalid)return -1;
        for(int j=0;j<i;j++)if(starts[i] && starts[i]==starts[j])return -1;
        found|=state<<i;
    }
    return found;
}
static int keepInterrupted(const char *stage,const char *s) {
    if(!directory(ARCHIVE "/Interrupted")) return 0;
    char dst[132];
    for(unsigned i=0;i<1000;i++) {
        if(i) sprintf(dst,ARCHIVE "/Interrupted/%s.%u",s,i);
        else sprintf(dst,ARCHIVE "/Interrupted/%s",s);
        FRESULT moved=f_rename(stage,dst);
        if(moved!=FR_EXIST) return moved==FR_OK;
    }
    return 0;
}
// Previous holds the old live file until the new one is published. If a reset
// interrupted rotation, keep the old file without replaying a partial rotation.
// Never discard New just because a live save exists. It may be a failed restore.
static int settle(SavePaths p,const char *s,int found) {
    if(found<0) return 0;
    if(found&(1<<PREVIOUS)) {
        if(found&(1<<LIVE_FILE)) {
            if(!keepInterrupted(p[PREVIOUS],s)) return 0;
        } else if(f_rename(p[PREVIOUS],p[0])!=FR_OK) return 0;
    }
    return !(found&(1<<NEW_FILE)) || keepInterrupted(p[NEW_FILE],s);
}
static int emulated(const char *s) {
    return !strcasecmp(s+strlen(s)-4,".esv");
}
static int compatible(const char *s,u32 n,u32 expected) {
    if(!expected || !sizeOK(n)) return 0;
    if(emulated(s)) return n==65536 && (expected==BZ_UNKNOWN_SIZE || expected==65536);
    if(expected!=BZ_UNKNOWN_SIZE) return n==expected;
    return n==512 || n==8192 || n==32768 || n==65536 || n==131072;
}
static int recover(SavePaths p,const char *s,int found,u32 expected) {
    if(found<0) return 0;
    // Previous is the interrupted live save. Older kernels used slot 1.
    // Check the candidate before moving it or archiving a staged file.
    int source=(found&(1<<PREVIOUS)) ? PREVIOUS : SLOT1;
    int missing=!(found&(1<<LIVE_FILE));
    if(missing && (found&(1<<source)) && !compatible(s,length(p[source]),expected)) return 0;
    if(!settle(p,s,found)) return 0;
    return !missing || source==PREVIOUS || !(found&(1<<SLOT1)) ||
           f_rename(p[SLOT1],p[LIVE_FILE])==FR_OK;
}
static int recoverForSize(const char *s,u32 expected) {
    if(!valid(s)) return 0;
    SavePaths p;
    paths(p,s);
    return recover(p,s,inspect(p),expected);
}
int bzRecover(const char *s) {
    return recoverForSize(s,BZ_UNKNOWN_SIZE);
}
static int rotate(SavePaths p,int found) {
    if((found&(1<<SLOT3)) && f_unlink(p[3])!=FR_OK) return 0;
    for(int i=2;i>=1;i--)
        if((found&(1<<i)) && f_rename(p[i],p[i+1])!=FR_OK) return 0;
    return f_rename(p[PREVIOUS],p[1])==FR_OK;
}
enum SaveIntent { BACKUP, CREATE, RESTORE };
static int commit(const char *s,u32 n,enum SaveIntent intent) {
    int creating=intent==CREATE;
    if(!valid(s) || !sizeOK(n) || !setup()) return 0;
    SavePaths p;
    paths(p,s);
    int found=inspect(p);
    if(!settle(p,s,found)) return 0;
    int live=found&((1<<LIVE_FILE)|(1<<PREVIOUS));
    if(creating && live) return 0;
    FILINFO st;
    if(live && status(p[0],0,&st)!=1) return 0;
    int mismatch=live && st.fsize!=n;
    if(mismatch && intent!=RESTORE) return 0;
    if(live && !mismatch) {
        int blank;
        int comparison=transfer(p[0],n,COMPARE_BYTES,&blank);
        if(comparison==IO_ERROR)return 0;
        if(comparison==IDENTICAL)return 1;
        u32 j=0;
        while(j<n && pReadCache[j]==pReadCache[0]) ++j;
        if(intent==BACKUP && !blank && j==n && (pReadCache[0]==0 || pReadCache[0]==255)) return 0;
    }
    // A stuck selector and legitimately repeated banks look identical.
    // Require consent only when this would actually publish a new file.
    if(intent==BACKUP && n==LIMIT && !memcmp(pReadCache,pReadCache+65536,65536) &&
       !bzConfirmFile("Both FRAM banks identical","Check cartridge. Back up anyway?",s))return 0;
    FIL f;
    if(f_open(&f,p[NEW_FILE],FA_CREATE_NEW|FA_WRITE)!=FR_OK) return 0;
    int ok=1;
    for(u32 i=0;i<n && ok;i+=2048) {
        UINT want=n-i>2048 ? 2048 : n-i, done;
        ok=f_write(&f,pReadCache+i,want,&done)==FR_OK && done==want;
    }
    if(ok) ok=f_sync(&f)==FR_OK;
    if(f_close(&f)!=FR_OK) return 0;
    if(!ok) {
        // Free a known partial blank on a full card. Other failures may hold progress.
        if(creating) f_unlink(p[NEW_FILE]);
        return 0;
    }
    if(transfer(p[NEW_FILE],n,COMPARE_BYTES,NULL)!=IDENTICAL) return 0;
    // Publication precedes rotation, even when restoring slot 3. Nothing in
    // history is expendable until the replacement is live.
    if(live && f_rename(p[0],p[PREVIOUS])!=FR_OK) return 0;
    if(f_rename(p[NEW_FILE],p[0])!=FR_OK) {
        // A failed rename may already have published the new directory entry.
        // Reinspect before moving anything, even for rollback.
        int after=inspect(p);
        if(live && after>=0 && !(after&1) && (after&(1<<PREVIOUS)))
            f_rename(p[PREVIOUS],p[0]);
        return 0;
    }
    if(live && (mismatch || !rotate(p,found))) {
        if(inspect(p)<0 || !keepInterrupted(p[PREVIOUS],s))
            bzNotice("Live save updated","Older file kept in Previous");
        else if(!mismatch)
            bzNotice("Live save updated","Older file kept in Interrupted");
    }
    return 1;
}
int bzCreate(const char *s,u32 n) {
    if(!n) return 1;
    if(!sizeOK(n)) return 0;
    memset(pReadCache,255,n);
    return commit(s,n,CREATE);
}
static int verifyFram(u32 n) {
    u8 sector[512] __attribute__((aligned(4)));
    int ok=1;
    for(u32 i=0;i<n;i+=512) {
        if(!(i&65535)) SetRampage(i ? 0x10 : 0);
        ReadSram(SRAMSaver+(i&65535),sector,512);
        if(memcmp(pReadCache+i,sector,512)) { ok=0; break; }
    }
    SetRampage(0);
    return ok;
}
int bzBackup(const char *s,u32 n) {
    if(!sizeOK(n) || !recoverForSize(s,n)) return 0;
    SetRampage(0);
    ReadSram(SRAMSaver,pReadCache,n>65536 ? 65536 : n);
    if(n>65536) {
        SetRampage(0x10);
        ReadSram(SRAMSaver,pReadCache+65536,n-65536);
        SetRampage(0);
    }
    return verifyFram(n) && commit(s,n,BACKUP);
}
// A T9 save for Alpha.gb.nes has the same name as the T10 save for Alpha.gb.
// Only use an existing full-name file or history after identifying its owner.
// Once claimed, it can no longer be imported under a different game's stem.
#define OWNER ARCHIVE "/Owners/"
static int ownership(const char *s) {
    char marker[132];
    sprintf(marker,OWNER "%s",s);
    return bzFileStatus(marker);
}
static int claim(const char *s,int found) {
    if(!emulated(s)) return 1;
    int owned=ownership(s);
    if(owned==1) return 1;
    if(!owned) {
        char marker[132];
        sprintf(marker,OWNER "%s",s);
        if(found && !bzConfirmFile("Assign save and backups?", "Only if for this exact game",s)) return 0;
        FIL f;
        if(directory("/SAVER") && directory(ARCHIVE) && directory(ARCHIVE "/Owners") &&
           f_open(&f,marker,FA_CREATE_NEW|FA_WRITE)==FR_OK && f_close(&f)==FR_OK) return 1;
    }
    bzNotice("Cannot claim save","Check card or name collision");
    return 0;
}
static int migrate(SavePaths p,const char *s,const char *game) {
    const char *ext=strrchr(game,'.');
    if(!ext || (strcasecmp(ext,".gb") && strcasecmp(ext,".gbc") && strcasecmp(ext,".nes"))) return 1;
    char old[104];
    sprintf(old,"%.*s.esv",(int)(ext-game),game);
    int owned=ownership(old);
    if(owned==1) return 1;
    paths(p,old);
    int found=inspect(p);
    if(owned<0 || found<0) { bzNotice("Old save conflict or SD error",old); return 0; }
    // Read the newest committed legacy copy in place. Never move its history.
    int source=found&(1<<LIVE_FILE) ? LIVE_FILE : PREVIOUS;
    if(!(found&(1<<source))) {
        for(source=1;source<=3;source++) if(found&(1<<source)) break;
        if(source>3) return 1;
    }
    char question[38];
    if(source==LIVE_FILE) strcpy(question,"Copy old .esv for this game?");
    else if(source==PREVIOUS) strcpy(question,"Copy old Previous save?");
    else sprintf(question,"Copy old .esv backup %d?",source);
    if(!bzConfirmFile(question,"Original file stays in place",game))
        return bzConfirm("Use a new save instead?","B cancels. Old file stays.");
    if(!transfer(p[source],65536,LOAD_BYTES,NULL) || !commit(s,65536,CREATE)) {
        bzNotice("Cannot copy legacy save","Expected 65536 bytes");
        return 0;
    }
    return 1;
}
static int prepare(const char *s,const char *game,u32 expected,int backingUp) {
    if(!valid(s)) return 0;
    SavePaths p;
    paths(p,s);
    int found=inspect(p);
    if(found<0) { bzNotice("Save name conflict or SD error",s); return 0; }
    if(found && !claim(s,found)) return 0;
    if(!recover(p,s,found,expected)) { bzNotice("Save recovery failed","Check the microSD card"); return 0; }
    if(found&((1<<LIVE_FILE)|(1<<PREVIOUS)|(1<<SLOT1))) return 1;
    if(found&((1<<SLOT2)|(1<<SLOT3))) {
        // A fresh FRAM backup publishes a live file without rotating history.
        // Launch and load still require the user to select a surviving backup.
        if(backingUp)return 1;
        bzNotice("Only older backups remain","Use Restore to choose a save");
        return 0;
    }
    if(!emulated(s)) return 1;
    // Don't create an ownership record if migration is cancelled or blocked.
    if(!migrate(p,s,game)) return 0;
    return found || claim(s,0);
}
int bzPrepareSave(const char *s,const char *game,u32 expected) {
    return prepare(s,game,expected,0);
}
static int loadSave(const char *s,u32 n,int manual) {
    SetRampage(0);
    if(!sizeOK(n) || !recoverForSize(s,n)) return 0;
    char live[132];
    sprintf(live,LIVE "%s",s);
    int blank=0;
    if(!transfer(live,n,LOAD_BYTES,manual?&blank:NULL)) return 0;
    // Confirm the exact bytes in the buffer before touching cartridge data.
    if(blank && !bzConfirmFile("SD save is blank","Erase FRAM progress? B cancels",s))return -1;
    Bank_Switching(0);
    SetRampage(0);
    WriteSram(SRAMSaver,pReadCache,n>65536 ? 65536 : n);
    if(n>65536) {
        SetRampage(0x10);
        WriteSram(SRAMSaver,pReadCache+65536,n-65536);
    }
    // Check bank zero *after* writing bank one, so a stuck bank selector
    // cannot turn a partial write into a successful launch and pending backup.
    return verifyFram(n);
}
int bzLoad(const char *s,u32 n) {
    return loadSave(s,n,0);
}
int bzFramTransfer(u32 index,u8 op) {
    if((op!=OP_LOAD && op!=OP_SAVE) || !bzOwnsFram(index))return 0;
    u32 n=bzManualSaveSize(index);
    if(n==BZ_UNKNOWN_SIZE) {
        bzNotice("Unknown save type","Check save mode before transfer");
        return 0;
    }
    const char *game=pNorFS[index].filename;
    char name[104];
    if(!n || !bzSaveName(name,game)) {
        bzNotice("Save unavailable","Check game name and save mode");
        return 0;
    }
    int backup=op==OP_SAVE;
    if(!bzConfirm(backup?"Back up FRAM to SD?":"Load save into FRAM?",name))return 0;
    if(!prepare(name,game,n,backup))return 0;
    if(backup)Bank_Switching(0);
    int result=backup?bzBackup(name,n):loadSave(name,n,1);
    if(result<0)return 0; // Cancelled at the blank-file warning.
    bzNotice(result?(backup?"Save backed up":"Save loaded"):"Save operation failed",name);
    return result;
}
int bzRestoreSlot(const char *s,int slot,u32 expected) {
    if(!valid(s) || slot<1 || slot>3) return 0;
    SavePaths p;
    paths(p,s);
    int found=inspect(p);
    if(found<0) return 0;
    u32 n=length(p[slot]);
    return compatible(s,n,expected) && claim(s,found) &&
           transfer(p[slot],n,LOAD_BYTES,NULL) && commit(s,n,RESTORE);
}
void bzSaveRestore(const char *game,u32 expected) {
    char s[104];
    SavePaths p;
    if(!bzSaveName(s,game)) { bzNotice("Choose a game","No save name available"); return; }
    if(!expected) { bzNotice("No save for this game","Restore unavailable"); return; }
    if(emulated(s)) expected=65536;
    paths(p,s);
    int found=bzDemo ? 0 : inspect(p);
    if(found<0) { bzNotice("Save name conflict or SD error",s); return; }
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
            if(!compatible(s,n,expected)) {
                bzNotice("Backup empty or wrong size","Choose another slot");
                continue;
            }
            int blank;
            if(!transfer(p[row],n,LOAD_BYTES,&blank)) { bzNotice("Cannot read backup",s); continue; }
            int unknown=expected==BZ_UNKNOWN_SIZE;
            if(unknown && !bzConfirmFile("GBA save size unverified","Restore without verified size?",game)) continue;
            int live=(found&(1<<LIVE_FILE)) ? LIVE_FILE : PREVIOUS;
            int current=found&(1<<live);
            int mismatch=current && length(p[live])!=n;
            if(mismatch && !bzConfirmFile("Different save sizes","Keep old file in Interrupted?",s)) continue;
            const char *detail=!current ? "No current save" : mismatch ?
                "Old file goes to Interrupted" : "Current save moves to slot 1";
            if(!bzConfirmFile(blank?"Restore a blank save?":"Restore this backup?",detail,s)) continue;
            // The dialogs and ownership check leave pReadCache untouched.
            // Publish exactly the bytes checked for blank data above.
            int ok=claim(s,found) && commit(s,n,RESTORE);
            bzNotice(ok?"Backup restored":"Restore failed",ok?
                     (unknown?"Size still unverified":"Ready to play"):"Check the card and save size");
            return;
        }
    }
}
// Preserve the stock 0x11 / sector count / name layout. T15.7 and stock
// zero-fill the remaining words. The flash driver writes word zero last.
enum { MARK_VERSION=53, MARK_CRC=54, MARK_WORDS=56, MARK_V1=0xB501 };
static int markerSize(const char *file,u32 n) {
    if(!valid(file))return 0;
    if(emulated(file))return n==65536;
    return n==512 || n==8192 || n==32768 || n==65536 || n==131072;
}
int bzMarkPending(const char *file,u32 n) {
    if(!markerSize(file,n))return 0;
    u16 *m=SAV_info_buffer;
    memset(m,0,512);
    m[0]=0x11;
    m[1]=n>>9;
    strcpy((char*)(m+2),file);
    m[MARK_VERSION]=MARK_V1;
    u32 sum=crc32((u8*)m,2*MARK_CRC);
    m[MARK_CRC]=(u16)sum;
    m[MARK_CRC+1]=sum>>16;
    return Save_sav_info(m,512);
}
void bzPending(void) {
    u16 *m=SAV_info_buffer;
    char *file=(char*)(m+2);
    u32 n;
    int legacy;
    for(;;) {
        for(int i=0;i<MARK_WORDS;i++)m[i]=Read_sav_info(i);
        int empty=1;
        for(int i=1;i<MARK_WORDS;i++)if(m[i]!=m[0])empty=0;
        if(empty && (!m[0] || m[0]==0xffff))return;
        n=(u32)m[1]<<9;
        legacy=!m[MARK_VERSION] && !m[MARK_CRC] && !m[MARK_CRC+1];
        u32 stored=m[MARK_CRC]|((u32)m[MARK_CRC+1]<<16);
        if(m[0]==0x11 && markerSize(file,n) &&
           (legacy || (m[MARK_VERSION]==MARK_V1 && stored==crc32((u8*)m,2*MARK_CRC))))break;
        bzNotice("Damaged save marker","No backup. Check cartridge.");
        if(bzConfirm("Retry marker read?","A retries   B shows options"))continue;
        if(bzConfirm("Discard unsaved progress?","Only if you accept losing it"))goto done;
    }
    // A pending T9 marker contains a save name but no game extension. Require
    // consent even with automatic backups on, without assigning a game owner.
    int unclaimed=valid(file) && emulated(file) && ownership(file)!=1;
    if(legacy || unclaimed || !gl_auto_save_sel) {
        const char *title=unclaimed ? "Unclaimed emulator save" :
            legacy ? "Legacy save: check name" : "Back up save?";
        while(!bzConfirmFile(title,unclaimed?"Back up progress to this name?":NULL,file)) {
            if(bzConfirm("Discard unsaved progress?","A discards   B returns to backup")) goto done;
        }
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
