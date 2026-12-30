#include <gba.h>
#include <stdio.h>
#include <string.h>
#include "ezkernel.h"
#include "Ezcard_OP.h"
#include "breeze.h"
#include "draw.h"

extern u16 gl_auto_save_sel, SAV_info_buffer[];
#include "save_manager.h"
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
    char parent[160]=".";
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
enum TransferMode { LOAD_BYTES, COMPARE_BYTES, CHECK_BLANK };
static int transfer(const char *p,u32 n,enum TransferMode mode,int *blank) {
    FIL f;
    u8 sector[512] __attribute__((aligned(4)));
    if(f_open(&f,p,FA_READ)!=FR_OK) return 0;
    int ok=f_size(&f)==n && n<=LIMIT;
    u8 all=255,any=0;
    for(u32 i=0;ok && i<n;i+=512) {
        UINT got;
        UINT want=n-i<512?n-i:512;
        ok=f_read(&f,sector,want,&got)==FR_OK && got==want;
        if(!ok) break;
        if(mode==COMPARE_BYTES) ok=!memcmp(pReadCache+i,sector,want);
        else if(mode==LOAD_BYTES) memcpy(pReadCache+i,sector,want);
        if(blank) for(unsigned j=0;j<want;j++){all&=sector[j]; any|=sector[j];}
    }
    if(blank) *blank=(all==255 || !any);
    return f_close(&f)==FR_OK && ok;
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
    for(int i=0;i<FILE_COUNT;i++) {
        int state=bzFileStatus(p[i]);
        if(state<0) return -1;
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
static int recover(SavePaths p,const char *s,int found) {
    if(!settle(p,s,found)) return 0;
    if((found&((1<<LIVE_FILE)|(1<<PREVIOUS))) || !(found&(1<<SLOT1))) return 1;
    // Older kernels moved the live file straight to slot 1 before publishing.
    u32 n=length(p[1]);
    return sizeOK(n) && (!emulated(s) || n==65536) && f_rename(p[1],p[0])==FR_OK;
}
int bzRecover(const char *s) {
    if(!valid(s)) return 0;
    SavePaths p;
    paths(p,s);
    return recover(p,s,inspect(p));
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
        int same=transfer(p[0],n,COMPARE_BYTES,NULL);
        if(same) return 1;
        // Distinguish a mismatch from a read error and reject erased SRAM.
        if(!transfer(p[0],n,CHECK_BLANK,&blank)) return 0;
        u32 j=0;
        while(j<n && pReadCache[j]==pReadCache[0]) ++j;
        if(intent==BACKUP && !blank && j==n && (pReadCache[0]==0 || pReadCache[0]==255)) return 0;
    }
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
    if(!transfer(p[NEW_FILE],n,COMPARE_BYTES,NULL)) return 0;
    // Publication precedes rotation, even when restoring slot 3. Nothing in
    // history is expendable until the replacement is live.
    if(live && f_rename(p[0],p[PREVIOUS])!=FR_OK) return 0;
    if(f_rename(p[NEW_FILE],p[0])!=FR_OK) {
        if(live) f_rename(p[PREVIOUS],p[0]); // settle retries on the next boot
        return 0;
    }
    if(live && (mismatch || !rotate(p,found))) {
        if(!keepInterrupted(p[PREVIOUS],s))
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
static void readCart(u32 n) {
    SetRampage(0);
    ReadSram(SRAMSaver,pReadCache,n>65536 ? 65536 : n);
    if(n>65536) {
        SetRampage(0x10);
        ReadSram(SRAMSaver,pReadCache+65536,n-65536);
        SetRampage(0);
    }
}
int bzBackup(const char *s,u32 n) {
    if(!sizeOK(n) || !bzRecover(s)) return 0;
    readCart(n);
    return commit(s,n,BACKUP);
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
int bzPrepareSave(const char *s,const char *game) {
    if(!valid(s)) return 0;
    SavePaths p;
    paths(p,s);
    int found=inspect(p);
    if(found<0) { bzNotice("Save name conflict or SD error",s); return 0; }
    if(found && !claim(s,found)) return 0;
    if(!recover(p,s,found)) { bzNotice("Save recovery failed","Check the microSD card"); return 0; }
    if(found&((1<<LIVE_FILE)|(1<<PREVIOUS)|(1<<SLOT1))) return 1;
    if(found&((1<<SLOT2)|(1<<SLOT3))) {
        bzNotice("Only older backups remain","Open Save manager");
        return 0;
    }
    if(!emulated(s)) return 1;
    // Don't create an ownership record if migration is cancelled or blocked.
    if(!migrate(p,s,game)) return 0;
    return found || claim(s,0);
}
static int writeCart(u32 n) {
    Bank_Switching(0);
    SetRampage(0);
    WriteSram(SRAMSaver,pReadCache,n>65536 ? 65536 : n);
    if(n>65536) {
        SetRampage(0x10);
        WriteSram(SRAMSaver,pReadCache+65536,n-65536);
    }
    // Check bank zero *after* writing bank one, so a stuck bank selector
    // cannot turn a partial write into a successful launch and pending backup.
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
int bzLoad(const char *s,u32 n) {
    SetRampage(0);
    if(!sizeOK(n) || !bzRecover(s)) return 0;
    char live[132];
    sprintf(live,LIVE "%s",s);
    if(!transfer(live,n,LOAD_BYTES,NULL)) return 0;
    return writeCart(n);
}
static int compatible(const char *s,u32 n,u32 expected) {
    if(!expected || !sizeOK(n)) return 0;
    if(emulated(s)) return n==65536 && (expected==BZ_UNKNOWN_SIZE || expected==65536);
    if(expected!=BZ_UNKNOWN_SIZE) return n==expected;
    return n==512 || n==8192 || n==32768 || n==65536 || n==131072;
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
void bzPending(void) {
    if(Read_sav_info(0)!=0x11) return;
    u32 n=(u32)Read_sav_info(1)<<9;
    u16 raw[52]={0};
    for(int i=0;i<51;i++) raw[i]=Read_sav_info(i+2);
    char *file=(char*)raw;
    // A pending T9 marker contains a save name but no game extension. Require
    // consent even with automatic backups on, without assigning a game owner.
    int unclaimed=valid(file) && emulated(file) && ownership(file)!=1;
    if(unclaimed || !gl_auto_save_sel) {
        const char *title=unclaimed ? "Unclaimed emulator save" : "Back up save?";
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

int smValid(const char *s) { return valid(s); }
int smCompatible(const char *s,u32 n,u32 expected) {
    return valid(s) && compatible(s,n,expected);
}
int smPending(void) { return bzDemo || Read_sav_info(0)==0x11; }
// An untagged .esv needs human identification. A known emulator suffix
// must agree with the destination even though all cores use a 64 KiB file.
static int platform(const char *s) {
    static const char *const tags[]={".gb.esv",".gbc.esv",".nes.esv",".sms.esv",".gg.esv",".lnx.esv"};
    size_t n=strlen(s);
    for(int i=0;i<6;i++) {
        size_t len=strlen(tags[i]);
        if(n>len && !strcasecmp(s+n-len,tags[i]))return i+1;
    }
    return 0;
}
int smImportMatch(const char *src,const char *dst) {
    if(!valid(src) || !valid(dst) || emulated(src)!=emulated(dst))return 0;
    int a=platform(src),b=platform(dst);
    return !a || !b || a==b;
}
int smHistory(const char *name) {
    if(!valid(name))return -1;
    SavePaths p;
    paths(p,name);
    return inspect(p);
}
static int stableCart(u32 n) {
    u8 buf[512] __attribute__((aligned(4)));
    readCart(n);
    int ok=1;
    for(u32 i=0;i<n;i+=512) {
        if(!(i&65535))SetRampage(i?0x10:0);
        ReadSram(SRAMSaver+(i&65535),buf,512);
        if(memcmp(buf,pReadCache+i,512)){ok=0;break;}
    }
    SetRampage(0);
    return ok;
}
// A null path explicitly selects the cartridge. Inspection never settles files.
int smInfo(const char *path,u32 n,SaveInfo *out) {
    memset(out,0,sizeof *out);
    if(bzDemo)return 0;
    if(path) {
        FILINFO st;
        int present=status(path,0,&st);
        if(present!=1)return out->state=present;
        out->date=st.fdate;
        out->time=st.ftime;
        out->bytes=st.fsize;
        if(st.fsize>LIMIT)return out->state=2;
        n=st.fsize;
        if(!transfer(path,n,LOAD_BYTES,&out->blank))return out->state=-1;
    } else {
        if(!sizeOK(n) || !stableCart(n))return out->state=-1;
        out->bytes=n;
        u32 i=0;
        while(i<n && pReadCache[i]==pReadCache[0])i++;
        out->blank=i==n && (!pReadCache[0] || pReadCache[0]==255);
    }
    out->crc=crc32(pReadCache,n);
    return out->state=1;
}
int smFolder(const char *path) {
    return !bzDemo && setup() && directory(path);
}
// Never truncate an existing file. Incomplete copies retain a .part suffix.
static int publish(const char *path,u32 n) {
    FIL f;
    char tmp[180];
    if(strlen(path)+6>sizeof tmp || n>LIMIT || bzFileStatus(path)!=0)return 0;
    sprintf(tmp,"%s.part",path);
    if(f_open(&f,tmp,FA_WRITE|FA_CREATE_NEW)!=FR_OK)return 0;
    int ok=1;
    for(u32 i=0;ok && i<n;i+=512) {
        UINT put;
        UINT want=n-i<512?n-i:512;
        ok=f_write(&f,pReadCache+i,want,&put)==FR_OK && put==want;
    }
    if(f_close(&f)!=FR_OK || !ok || !transfer(tmp,n,COMPARE_BYTES,NULL))return 0;
    return f_rename(tmp,path)==FR_OK && transfer(path,n,COMPARE_BYTES,NULL);
}
static int preserve(const char *s,u32 n,char *dst) {
    if(!smFolder(SM_SAFE))return 0;
    for(unsigned i=1;i<=999;i++) {
        sprintf(dst,SM_SAFE "/%s.%u",s,i);
        int exists=bzFileStatus(dst);
        if(exists<0)return 0;
        if(!exists) {
            char tmp[160];
            sprintf(tmp,"%s.part",dst);
            if(!bzFileStatus(tmp))return publish(dst,n);
        }
    }
    return 0;
}
int smNewSet(char *out) {
    if(!smFolder(SM_EXPORT))return 0;
    for(int i=1;i<10000;i++) {
        sprintf(out,SM_EXPORT "/SET%04d",i);
        FRESULT r=f_mkdir(out);
        if(r!=FR_EXIST)return r==FR_OK;
    }
    return 0;
}
int smExport(const char *src,const char *dir,const char *name) {
    char dst[160];
    SaveInfo a;
    if(!valid(name) || strlen(dir)>50 || smInfo(src,0,&a)!=1)return 0;
    sprintf(dst,"%s/%s",dir,name);
    return publish(dst,a.bytes);
}
static int goodLabel(const char *label) {
    return label && *label && strlen(label)<=16 &&
           strspn(label,"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")==strlen(label);
}
int smSlot(const char *s,int id,char *path) {
    if(!valid(s) || id<1 || id>5)return -1;
    char dir[132];
    sprintf(dir,SM_SLOTS "/%s",s);
    FILINFO st;
    int present=status(dir,1,&st);
    if(present!=1)return present;
    DIR d;
    if(f_opendir(&d,dir)!=FR_OK)return -1;
    int found=0;
    FRESULT r;
    while((r=f_readdir(&d,&st))==FR_OK && *st.fname) {
        char *t=st.fname;
        if(t[0]!='0'+id || t[1]!=' ')continue;
        char *ext=strrchr(t,'.');
        if(found || (st.fattrib&AM_DIR) || !ext || strcasecmp(ext,s+strlen(s)-4)) {
            found=-1;break;
        }
        *ext=0;
        if(!goodLabel(t+2)){found=-1;break;}
        *ext='.';
        sprintf(path,"%s/%s",dir,t);
        found=1;
    }
    return f_closedir(&d)==FR_OK && r==FR_OK ? found:-1;
}
int smEdit(const char *s,int id,int action,const char *label,u32 expected) {
    char old[160],dir[132],dst[160],tmp[160],live[112];
    if(smPending())return 0;
    int exists=smSlot(s,id,old);
    if(exists<0 || (exists && bzFileStatus(old)!=1))return 0;
    if(action==SM_DELETE)return exists && f_unlink(old)==FR_OK;
    if(!goodLabel(label))return 0;
    sprintf(dir,SM_SLOTS "/%s",s);
    sprintf(dst,"%s/%d %s%s",dir,id,label,s+strlen(s)-4);
    if(action==SM_RENAME)return exists && f_rename(old,dst)==FR_OK;
    if(action!=SM_STORE)return 0;
    sprintf(live,LIVE "%s",s);
    SaveInfo a;
    if(smInfo(live,0,&a)!=1 || !compatible(s,a.bytes,expected) ||
       !smFolder(SM_SLOTS) || !directory(dir) || !preserve(s,a.bytes,tmp))return 0;
    // The new snapshot stays recoverable in Safety until publication succeeds.
    if(exists) {
        char backup[160];
        SaveInfo b;
        if(smInfo(old,0,&b)!=1 || !preserve(s,b.bytes,backup) || f_unlink(old)!=FR_OK)return 0;
        if(f_rename(tmp,dst)==FR_OK)return 1;
        // If the card still accepts writes, put the old label and data back.
        // Otherwise both the new and old snapshots remain under Safety.
        f_rename(backup,old);
        return 0;
    }
    return f_rename(tmp,dst)==FR_OK;
}
static int unchanged(const char *path,u32 size,const SaveInfo *before) {
    SaveInfo now;
    smInfo(path,size,&now);
    return now.state==before->state && now.bytes==before->bytes && now.crc==before->crc;
}
extern u32 Get_savefilesize(BYTE mode);
int smReplace(const char *s,const char *src,u32 expected,int index,int toCart,
              const SaveInfo *from,const SaveInfo *to) {
    if(smPending() || from->state!=1 || !smCompatible(s,from->bytes,expected) ||
       (to->state!=0 && to->state!=1))return 0;
    if(!src || toCart) {
        char key[104];
        if(index<0 || !bzOwnsFram(index) || !bzSaveName(key,pNorFS[index].filename) ||
           !bzNameEqual(key,s) || expected==BZ_UNKNOWN_SIZE ||
           expected!=Get_savefilesize(pNorFS[index].reserved1?0xee:pNorFS[index].savemode))return 0;
    }
    int found=smHistory(s);
    if(found<0)return 0;
    char live[112],backup[160];
    sprintf(live,LIVE "%s",s);
    if(toCart && (!src || strcmp(live,src)))return 0;
    char prior[132];
    sprintf(prior,ARCHIVE "/Previous/%s",s);
    const char *target=!(found&1) && (found&(1<<PREVIOUS))?prior:live;
    if(!unchanged(toCart?NULL:target,expected,to))return 0;
    if(to->state && !preserve(s,to->bytes,backup))return 0;
    if(!unchanged(src,expected,from) || smPending())return 0;
    if(toCart)return transfer(src,expected,COMPARE_BYTES,NULL) && writeCart(expected);
    return claim(s,found) && commit(s,from->bytes,RESTORE) &&
           transfer(live,from->bytes,COMPARE_BYTES,NULL);
}
