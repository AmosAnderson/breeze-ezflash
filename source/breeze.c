#include <gba.h>
#include <string.h>
#include <stdio.h>
#include "ezkernel.h"
#include "Ezcard_OP.h"
#include "NORflash_OP.h"
#include "RTC.h"
#include "draw.h"
#include "lang.h"
#include "breeze.h"

extern FM_FILE_FS pFilename_buffer[];
extern FM_Folder_FS pFolder[];
extern u8 NOR_FAT_buffer[];
extern u16 gl_show_Thumbnail;
extern char currentpath_temp[];
extern u32 Load_Thumbnail(char *);
extern u32 Check_file_type(char *);
extern u32 Get_savefilesize(BYTE mode);
extern void SD_list_L_START(u32,u32,u32);
extern void Show_MENU(u32,PAGE_NUM,u32,u32,u32,u32);
extern void Show_MENU_btn(void);
extern void Sort_folder(u32),Sort_file(u32);
extern void Show_NOR_fat_use(void);
extern void ShowTime(u32,u32);
extern void CheckSwitch(void);

#define ROWS 8
#define MAX_FAV 8
#define RECENTS 10
#define MAXPATH 360
struct prefs {
    u32 magic,sequence;
    u8 speed,clean,theme,verify,art;
    char last[MAXPATH];
    char favorites[MAX_FAV][MAXPATH];
    char recent[RECENTS][100];
    // T12 ended here with three padding bytes and a CRC.
    u32 order[MAX_NOR];
    u8 startup,sort,ordered,extended;
    u32 secondary[MAX_NOR];
    u16 pages[MAX_NOR];
    u32 check;
};
static struct prefs pref EWRAM_BSS;
static u16 sdpos,norpos;
static int includeChildren,returnToHits;
static u8 view[MAX_NOR] EWRAM_BSS;
static const char *boots[]={"Last selection","SD root","NOR games","Favorites","Recent games"};
static const char *sorts[]={"Catalog order","Title A-Z","Recent first","Largest first","Favorites first","Manual order"};
static unsigned sdPart,sdParts,longNames;
u16 bzAccent=RGB(12,29,27), bzFocus=RGB(2,13,16);
int bzDemo;
static const char *const stores[]={"/BREEZE/A.DAT","/BREEZE/B.DAT"};

void bzText(const char *s,int x,int y,u16 c) {
    DrawHZText12((char*)s,0,x,y,c,1);
}
static void releaseKeys(void) {
    do {VBlankIntrWait();scanKeys();keysUp();keysDown();keysDownRepeat();}while(keysHeld());
}
unsigned bzPress(void) {
    unsigned k;
    do {VBlankIntrWait();scanKeys();k=keysDown();} while(!k);
    return k;
}
static void panel(int x,int y,int w,int h) {
    Clear(x,y,w,h,BZ_PANEL,1);
    Clear(x,y,w,2,bzAccent,1);
}
static void dialog(const char *s,const char *t,const char *buttons) {
    Clear(0,0,240,160,BZ_BG,1);
    panel(9,46,222,70);
    DrawHZText12((char*)s,34,17,55,bzAccent,1);
    DrawHZText12((char*)t,34,17,72,BZ_INK,1);
    bzText(buttons,17,94,BZ_MUTED);
}
void bzNotice(const char *s,const char *t) {
    dialog(s,t,"B  Back");
    while(!(bzPress()&KEY_B)){}
}
// Show the whole path before enabling confirmation, including the extension.
int bzConfirmFile(const char *heading,const char *prompt,const char *path) {
    const char *start=path;
    for(;;) {
        const char *next=start;
        Clear(0,0,240,160,BZ_BG,1);
        panel(5,4,230,152);
        DrawHZText12((char*)heading,36,12,10,bzAccent,1);
        if(prompt)DrawHZText12((char*)prompt,36,12,25,BZ_INK,1);
        for(int row=0;row<7 && *next;row++) {
            char line[37];
            int n=0;
            while(*next && n<36) {
                u8 ch=*next;
                if(ch>=0x81 && ch<=0xfe && next[1]) {
                    if(n==35)break;
                    line[n++]=*next++;
                }
                line[n++]=*next++;
            }
            line[n]=0;
            bzText(line,12,41+row*13,BZ_INK);
        }
        bzText(*next?"A  More                 B  Cancel":
               start==path?"A  Confirm              B  Cancel":
               "A  Confirm   Left  Prev   B  Cancel",12,138,BZ_MUTED);
        unsigned k=bzPress();
        if(k&KEY_B)return 0;
        if(k&KEY_LEFT)start=path;
        else if(k&KEY_A) {
            if(!*next)return 1;
            start=next;
        }
    }
}
int bzConfirm(const char *s,const char *t) {
    if(strlen(t)>34)return bzConfirmFile(s,NULL,t);
    dialog(s,t,"A  Confirm           B  Cancel");
    for(;;){unsigned k=bzPress();if(k&KEY_B)return 0;if(k&KEY_A)return 1;}
}
void bzStatus(const char *s) {
    panel(9,110,222,33);
    bzText(s,18,121,BZ_INK);
}
void bzSplash(void) {
    DrawPic(gImage_splash,0,0,240,160,0,0,1);
    for(int i=0;i<48;i++) {VBlankIntrWait();scanKeys();if(keysDown())break;}
}
void bzHeader(int page) {
    static u16 *const screens[]={gImage_NOR,gImage_SD,gImage_SET,gImage_HELP};
    if(page<NOR_list || page>HELP)page=SET_win;
    u16 *img=screens[page];
    // Blit the correct strip directly. No extra frame buffer or artwork filtering.
    u16 *top=pref.theme ? gImage_BREEZE_TABS+((pref.theme-1)*4+page)*240*20 : img;
    DrawPic(top,0,0,240,20,0,0,1);
    DrawPic(img+240*20,0,20,240,140,0,0,1);
    if(page==SET_win)bzText("L  Library                   R  Help",7,137,bzAccent);
}
void bzHelp(void) {
    bzHeader(HELP);
    const char *const tips[]={"L / R     Switch tabs","D-pad     Move / page","A         Game actions","Start     Library menu","Select    Toggle art","L + Start Delete SD file","L + R + Start   Reset","L + R + Select  Cheats"};
    for(int i=0;i<8;i++)bzText(tips[i],7,25+14*i,i<6?BZ_INK:BZ_MUTED);
    DrawPic(gImage_English_manual,164,31,70,70,0,0,1);
    bzText("Air manual",169,105,bzAccent);
    char v[40];
    if(bzDemo) strcpy(v,BZ_VERSION "     PREVIEW");
    else sprintf(v,BZ_VERSION "    FW%u   K1.06",Read_FPGA_ver()&255);
    bzText(v,7,143,bzAccent);
    while(!(bzPress()&(KEY_L|KEY_B))){}
}
void bzResetState(void) {
    memset(&pref,0,sizeof pref);
    pref.clean=1; pref.speed=1; pref.verify=1; pref.art=gl_show_Thumbnail;
    sdpos=norpos=0;
    includeChildren=returnToHits=0;
    sdPart=longNames=0;sdParts=1;
}
static u32 check(struct prefs *v) {
    return crc32((unsigned char*)v,__builtin_offsetof(struct prefs,check));
}
static int readPref(int id,struct prefs *v) {
    FIL f; UINT got;
    if(f_open(&f,stores[id],FA_READ)!=FR_OK) return 0;
    int ok=f_read(&f,v,sizeof *v,&got)==FR_OK;
    f_close(&f);
    if(!ok)return 0;
    const unsigned old=__builtin_offsetof(struct prefs,order);
    _Static_assert(__builtin_offsetof(struct prefs,order)==4256,"legacy settings layout");
    const unsigned t13=__builtin_offsetof(struct prefs,secondary);
    _Static_assert(__builtin_offsetof(struct prefs,secondary)==4516,"T13 layout");
    if(got==old+4 && v->magic==0x365a5242 && v->order[0]==crc32((u8*)v,old)){
        memset((u8*)v+old,0,sizeof *v-old);
    }else if(got==t13+4 && v->magic==0x375a5242 && v->secondary[0]==crc32((u8*)v,t13)){
        memset((u8*)v+t13,0,sizeof *v-t13);
        v->extended=0;
    }else if(got!=sizeof *v || v->magic!=0x385a5242 || v->check!=check(v))return 0;
    if(v->startup>=5 || v->sort>=6 || v->ordered>MAX_NOR || v->extended>1)return 0;
    for(int i=0;i<MAX_FAV;i++){
        char *s=v->favorites[i];
        if(s[MAXPATH-1] || (*s && *s!='#' && *s!='/'))return 0;
    }
    for(int i=0;i<RECENTS;i++)if(v->recent[i][99])return 0;
    return v->theme<3 &&
        v->speed<3 && v->clean<3 && !v->last[MAXPATH-1];
}
static int store(void) {
    if(bzDemo)return 1;
    FRESULT r=f_mkdir("/BREEZE");
    if(r!=FR_OK && r!=FR_EXIST) return 0;
    FIL f;UINT done;
    pref.magic=0x385a5242;pref.sequence++;pref.check=check(&pref);
    int id=pref.sequence&1;
    int ok=f_open(&f,stores[id],FA_CREATE_ALWAYS|FA_WRITE)==FR_OK;
    if(ok){
        ok=f_write(&f,&pref,sizeof pref,&done)==FR_OK && done==sizeof pref;
        ok=f_close(&f)==FR_OK && ok;
    }
    if(!ok || !readPref(id,(struct prefs*)pReadCache) || memcmp(pReadCache,&pref,sizeof pref)){
        pref.sequence--;return 0;
    }
    return 1;
}
// Browser edits are synchronous. Leave the first 8 KiB for store() readback.
// No search, artwork load or game I/O may run between beginEdit and persist.
_Static_assert(sizeof pref<=8192 && MAX_pReadCache_size>=16384,"preference scratch");
static void apply(void);
static void beginEdit(void){
    memcpy(pReadCache+8192,&pref,sizeof pref);
}
static void persist(void) {
    if(!memcmp(&pref,pReadCache+8192,sizeof pref) || store())return;
    memcpy(&pref,pReadCache+8192,sizeof pref);
    apply();
    bzNotice("Preferences not saved","Previous settings restored");
}
static void apply(void) {
    bzAccent=BREEZE_COLORS[pref.theme][0];
    bzFocus=BREEZE_COLORS[pref.theme][1];
    setRepeat(pref.speed==0?22:pref.speed==1?16:11,pref.speed==0?6:pref.speed==1?3:2);
}
int bzVerify(void) {return pref.verify;}
// FatFs uppercases decoded characters. A CP936 trail byte can itself
// look like an ASCII letter, so comparing individual bytes merges names.
static DWORD nameChar(const char **p) {
    unsigned c=(u8)*(*p)++;
    if(c>=0x81 && c<=0xfe) {
        if(!**p)return 0;
        c=(c<<8)|(u8)*(*p)++;
    }
    if(c<128)return c>='a' && c<='z' ? c-32 : c;
    return ff_wtoupper(ff_oem2uni(c,FF_CODE_PAGE));
}
int bzNameEqual(const char *a,const char *b) {
    while(*a && *b) {
        DWORD x=nameChar(&a),y=nameChar(&b);
        if(!x || x!=y)return 0;
    }
    return !*a && !*b;
}
static int installed(const char *s) {
    for(u32 i=0;i<game_total_NOR;i++) if(bzNameEqual(pNorFS[i].filename,s))return i;
    return -1;
}
int bzDuplicate(const char *name) {
    if(installed(name)<0) return 0;
    bzNotice("Already installed","Open this game on the NOR tab");
    return 1;
}
void bzWriteProgress(u32 done,u32 total) {
    char msg[36];
    unsigned pc=done>=total?100:(u32)(((unsigned long long)done*100)/total);
    sprintf(msg,"%s   %3u%%",pref.verify?"Write + verify":"Writing to NOR",pc);
    Clear(0,127,240,33,BZ_BG,1);
    bzText(msg,10,131,BZ_INK);
    Clear(10,148,220,4,BZ_PANEL,1);
    if(pc) Clear(10,148,220*pc/100,4,bzAccent,1);
}
static void usage(u32 *free,u32 *best) {
    u32 run=0;*free=*best=0;
    for(u32 i=0;i<NOR_FAT_SIZE;i++){
        if(NOR_FAT_buffer[i])run=0;
        else { ++*free; if(++run>*best)*best=run; }
    }
}
void bzSpace(void) {
    if(nor_error) {
        if(bzDemo) { bzNotice(nor_error,"Preview only"); return; }
        const char *actions[]={"Repair NOR catalog","Erase all NOR games"};
        int action=bzList("NOR RECOVERY",actions,2,0);
        if(action==0 && bzConfirm(nor_error,"Attempt NOR catalog repair?")) {
            int ok=RepairCatalog();
            if(Check_NOR_flash() && ok) bzNotice("Catalog restored","Check your games");
            else bzNotice("Repair failed","Check cartridge and catalog");
        } else if(action==1 && bzConfirm("Removing Mode B assignment","Backed up cartridge progress?") && bzConfirm("Erase ALL games on NOR?","This cannot be undone.")) {
            FormatNor();
            Check_NOR_flash();
        }
        return;
    }
    u32 free,best;usage(&free,&best);
    char line[38];
    bzHeader(NOR_list);
    bzText("NOR STORAGE",9,25,bzAccent);
    sprintf(line,"%lu of 120 MiB used   %lu/64 games",(960-free)/8,game_total_NOR);
    bzText(line,9,41,BZ_INK);
    for(int i=0;i<960;i++)Clear(24+i%96*2,57+i/96*4,2,3,NOR_FAT_buffer[i]?bzAccent:RGB(7,10,15),1);
    sprintf(line,"Free          %lu KiB",free*128);bzText(line,9,101,BZ_INK);
    sprintf(line,"Largest gap   %lu KiB",best*128);bzText(line,9,117,BZ_INK);
    int retry=!bzDemo && !game_total_NOR;
    bzText(retry?"A  Erase / retry          B  Back":
           game_total_NOR?"A  Check all              B  Back":"B  Back",9,143,BZ_MUTED);
    for(;;) {
        unsigned k=bzPress();
        if(k&KEY_B)return;
        if(game_total_NOR && (k&KEY_A)){bzCheckAll();return;}
        if(retry && (k&KEY_A)) {
            if(bzConfirm("Erase ALL games on NOR?","This cannot be undone.")) {
                FormatNor();
                Check_NOR_flash();
            }
            return;
        }
    }
}
void bzRecent(char *file) {
    int i=0;
    while(i<RECENTS-1 && !bzNameEqual(pref.recent[i],file))i++;
    // Remember the NOR selection at launch. Browsing and read checks
    // must not write the preferences file.
    if(!i && pref.last[0]=='#' && !strcmp(pref.last+1,file))return;
    beginEdit();
    snprintf(pref.last,sizeof pref.last,"#%s",file);
    memmove(pref.recent+1,pref.recent,100*i);
    strcpy(pref.recent[0],file);
    persist();
}

static void title(char *dst,const char *name) {
    strcpy(dst,name);
    if(!pref.clean)return;
    char *dot=strrchr(dst,'.');
    if(dot && Check_file_type(dst)!=255)*dot=0;
    if(pref.clean==2){
        const char *tags[]={" (USA"," (Europe"," (Japan"," (World"," (Rev "," (Asia"," (Australia"," (Canada"," (France"," (Germany"," (Spain"," (Italy"," (Korea"," (Brazil"," (China"," (UK)"};
        for(unsigned i=0;i<sizeof tags/sizeof *tags;i++){
            char *a=strstr(dst,tags[i]);
            if(a && a!=dst){
                char *b=strchr(a,')');
                if(b)memmove(a,b+1,strlen(b+1)+1);
            }
        }
    }
}
static const char *item(int page,unsigned index) {
    if(page==NOR_list)return pNorFS[view[index]].filename;
    if(index<folder_total)return pFolder[index].filename;
    return pFilename_buffer[index-folder_total].filename;
}
static int full(char *dst,int page,unsigned index) {
    const char *s=item(page,index);
    if(page==NOR_list) return snprintf(dst,MAXPATH,"#%s",s)<MAXPATH;
    return snprintf(dst,MAXPATH,"%s%s%s",currentpath,strcmp(currentpath,"/")?"/":"",s)<MAXPATH;
}
static int favorite(const char *key) {
    if(!*key)return -1;
    for(int i=0;i<MAX_FAV;i++)if(bzNameEqual(key,pref.favorites[i]))return i;
    return -1;
}
static void toggle(const char *key) {
    int i=favorite(key);
    beginEdit();
    if(i<0){
        for(i=0;i<MAX_FAV && *pref.favorites[i];i++);
        if(i==MAX_FAV){bzNotice("Favorites full","Remove a favorite first");return;}
        strcpy(pref.favorites[i],key);
    }else *pref.favorites[i]=0;
    persist();
}
// The only indices passed to cartridge operations are physical catalog indices.
static u32 identity(unsigned slot) {
    char *s=pNorFS[slot].filename;
    return crc32((u8*)s,strlen(s));
}
static u32 secondaryId(unsigned slot){
    const u8 *s=(const u8*)pNorFS[slot].filename;
    u32 hash=2166136261u;
    while(*s)hash=(hash^*s++)*16777619u;
    return hash;
}
static u32 rankOf(unsigned slot) {
    const char *s=pNorFS[slot].filename;
    if(pref.sort==2){
        for(int i=0;i<RECENTS;i++)if(bzNameEqual(s,pref.recent[i]))return i;
        return RECENTS;
    }
    if(pref.sort==3)return ~pNorFS[slot].filesize;
    if(pref.sort==4){
        for(int i=0;i<MAX_FAV;i++)
            if(pref.favorites[i][0]=='#' && bzNameEqual(s,pref.favorites[i]+1))return 0;
        return 1;
    }
    if(pref.sort==5){
        u32 id=identity(slot);
        u32 other=secondaryId(slot);
        unsigned fallback=MAX_NOR;
        for(unsigned i=0;i<pref.ordered;i++){
            if(id!=pref.order[i])continue;
            // T13 ties retain physical order until the next manual move.
            if(!pref.extended)return i;
            if(other!=pref.secondary[i])continue;
            if(pNorFS[slot].rompage==pref.pages[i])return i;
            if(fallback==MAX_NOR)fallback=i; // reinstalled at another page
        }
        return fallback;
    }
    return slot;
}
static void reorder(int selected) {
    u32 ranks[MAX_NOR];
    for(unsigned i=0;i<game_total_NOR;i++){
        ranks[i]=rankOf(i);
        unsigned j=i;
        while(j){
            unsigned prev=view[j-1];
            if(pref.sort==1 ? strcasecmp(pNorFS[prev].filename,pNorFS[i].filename)<=0 :
                              ranks[prev]<=ranks[i])break;
            view[j]=prev;
            j--;
        }
        view[j]=i;
    }
    norpos=0;
    for(unsigned i=0;i<game_total_NOR;i++)if(view[i]==selected)norpos=i;
}
static void arrange(void){
    int selected=norpos<game_total_NOR?view[norpos]:-1;
    const char *choices[7];
    for(int i=0;i<6;i++)choices[i]=sorts[i];
    choices[6]="Move selected game...";
    int mode=bzList("NOR DISPLAY ORDER",choices,7,pref.sort);
    if(mode<0)return;
    beginEdit();
    if(mode==6){
        if(selected<0){bzNotice("NOR empty","Install a game first");return;}
        const char *names[MAX_NOR];
        for(unsigned i=0;i<game_total_NOR;i++)names[i]=item(NOR_list,i);
        int dest=bzList("MOVE TO THIS POSITION",names,game_total_NOR,norpos);
        if(dest<0)return;
        int step=dest>norpos?1:-1;
        for(int i=norpos;i!=dest;i+=step)view[i]=view[i+step];
        view[dest]=selected;
        pref.ordered=game_total_NOR;
        pref.extended=1;
        for(unsigned i=0;i<game_total_NOR;i++){
            pref.order[i]=identity(view[i]);
            pref.secondary[i]=secondaryId(view[i]);
            pref.pages[i]=pNorFS[view[i]].rompage;
        }
        mode=5;
    }
    pref.sort=mode;
    persist();
    reorder(selected);
}
static void icon(int x,int y,int index,u16 c) {
    static const unsigned short pixels[][10]={
        {0x380,0x3ff,0x201,0x3ff,0x301,0x301,0x301,0x301,0x3ff,0},
        {0x3ff,0x201,0x2fd,0x285,0x2fd,0x201,0x201,0x3ff,0x154,0},
        {0x1fe,0x102,0x17a,0x14a,0x17a,0x102,0x152,0x10a,0x1fe,0},
        {0,0x3ff,0x201,0x281,0x3c5,0x289,0x201,0x3ff,0,0},
        {0x030,0x030,0x078,0x3ff,0x1fe,0x0fc,0x0fc,0x1ce,0x102,0},
        {0x1fe,0x102,0x162,0x1f2,0x16a,0x102,0x1fe,0x0a8,0x0a8,0}
    };
    u16 *v=VideoBuffer;
    for(int r=0;r<10;r++)for(int j=0;j<10;j++)
        if(pixels[index][r]&(512>>j)) v[(r+y)*240+j+x]=c;
}
static void drawRow(int page,int row,int index,int active,int art,int scroll) {
    int y=(art?21:23)+15*row,folder=page==SD_list && (unsigned)index<folder_total;
    const char *s=item(page,index);
    int type=folder?0:Check_file_type((char*)s);
    char key[MAXPATH],name[104],size[16];
    full(key,page,index);
    int star=favorite(key)>=0;
    int oncart=!folder && page==SD_list && installed(s)>=0;
    if(folder)strcpy(name,s);else title(name,s);
    int shortrow=art && row>=3;
    int w=shortrow?109:232;
    int columns=shortrow?14:28;
    u16 bg=active?bzAccent:(row&1?RGB(2,4,7):BZ_BG);
    u16 fg=active?BZ_BG:BZ_INK;
    Clear(4,y+1,w,12,bg,1);Clear(6,y,w-4,14,bg,1);
#ifdef BREEZE_S8
#ifdef BREEZE_LYNX
    if(type==6)type=2;
#endif
    if(type==4)type=2; // Handheld icon
    if(type==5)type=3; // Console icon
#endif
    icon(9,y+3,star?4:folder?0:page==NOR_list?5:type==3?3:type==1||type==2?2:1,
        active?BZ_BG:star?BZ_GOLD:folder?RGB(14,23,31):bzAccent);
    if((int)strlen(name)>columns && scroll>0) {
        int p=scroll%(strlen(name)+10);
        if(p>=(int)strlen(name))p=0;
        for(int j=0;j<p;j++)if((u8)name[j]>=0x81 && ++j==p) p++;
        if(p<(int)strlen(name))memmove(name,name+p,strlen(name+p)+1);
    }
    DrawHZText12(name,columns,24,y+1,fg,1);
    if(shortrow)return;
    if(folder)strcpy(size,"DIR");
    else {
        u32 n=page==NOR_list?pNorFS[view[index]].filesize:pFilename_buffer[index-folder_total].filesize;
        if(n>=1048576)sprintf(size,"%luM",n>>20);
        else sprintf(size,"%luK",n>>10);
    }
    if(page==NOR_list && bzOwnsFram(view[index]))bzText("B",196,y+1,active?BZ_BG:BZ_GOLD);
    if(oncart)icon(195,y+3,5,active?BZ_BG:BZ_GOLD);
    bzText(size,231-6*strlen(size),y+1,active?BZ_BG:BZ_MUTED);
}

static void clockbar(void) {
    if(bzDemo){bzText("12:45",204,4,BZ_INK);return;}
    u8 tm[3];char line[12];
    rtc_enable();rtc_gettime(tm);rtc_disenable();
    sprintf(line,"%02x:%02x",tm[0]&63,tm[1]&127);
    Clear(203,4,35,12,RGB(3,4,8),1);bzText(line,204,4,BZ_INK);
}
static void footer(int page,int pos,int count) {
    char msg[38];
    Clear(0,145,240,15,BZ_PANEL,1);
    if(page==SD_list && returnToHits){
        bzText("A Open    B Results    Start Menu",7,146,bzAccent);
        return;
    }
    if(page==NOR_list && !nor_error){
        u32 free,best;usage(&free,&best);
        sprintf(msg,"%luM free  %luM max",free/8,best/8);
    }else if(page==SD_list && sdParts>1)
        sprintf(msg,"%d/%d  Part %u/%u",pos+1,count,sdPart+1,sdParts);
    else sprintf(msg,"%d / %d%s",count?pos+1:0,count,page==SD_list && longNames?" Long names":"");
    bzText(msg,7,146,bzAccent);
    if(page==SD_list && (sdParts>1 || longNames))
        bzText(longNames?"Start  Limits":"Start  Parts",153,146,longNames?BZ_GOLD:BZ_INK);
    else bzText("A Open  Start Menu",127,146,BZ_INK);
}
static void draw(int page,int pos,int top,int count) {
    bzHeader(page);
    clockbar();
    int art=page==SD_list && count && pref.art && (unsigned)pos>=folder_total &&
            Check_file_type((char*)item(page,pos))==0;
    if(!count) {
        bzText(page==NOR_list?(nor_error?nor_error:"NOR empty"):"Folder empty",12,66,BZ_INK);
        bzText(page==NOR_list && nor_error?"Start > NOR storage":"Start  Library menu",12,84,bzAccent);
    }
    for(int i=0;i<ROWS && i+top<count;i++)drawRow(page,i,i+top,i+top==pos,art,0);
    footer(page,pos,count);
    if(art) {
        int found=Load_Thumbnail((char*)item(page,pos));
        DrawPic(found?(void*)(pReadCache+0x10036):gImage_NOTFOUND,116,65,120,80,0,0,1);
    }
}
int bzList(const char *heading,const char **names,int n,int start) {
    int at=start,top=0;
    for(;;){
        if(at<top)top=at;
        if(at>=top+7)top=at-6;
        Clear(0,0,240,160,BZ_BG,1);
        panel(10,7,220,146);
        bzText(heading,20,14,bzAccent);
        if(n>7){
            char page[16];
            snprintf(page,sizeof page,"%d/%d",at+1,n);
            bzText(page,218-6*strlen(page),14,BZ_MUTED);
        }
        for(int i=top;i<n && i<top+7;i++) {
            int y=32+(i-top)*14;
            if(i==at)Clear(16,y-1,208,14,bzAccent,1);
            DrawHZText12((char*)names[i],33,20,y,at==i?BZ_BG:BZ_INK,1);
        }
        bzText("A  Choose                B  Back",20,135,BZ_MUTED);
        unsigned k=bzPress();
        if(k&KEY_B)return -1;
        if(k&KEY_A)return at;
        if(k&KEY_UP)at=at?at-1:n-1;
        if(k&KEY_DOWN)at=(at+1)%n;
    }
}
static void options(void) {
    beginEdit();
    int row=0;
    const char *modes[]={"Original","No extension","Short titles"};
    const char *colors[]={"Lagoon","Mint","Sunrise"};
    const char *speeds[]={"Relaxed","Normal","Fast"};
    for(;;){
        char a[36],b[36],c[36],d[36],e[36],f[36];
        sprintf(a,"File names        %s",modes[pref.clean]);
        sprintf(b,"Key repeat        %s",speeds[pref.speed]);
        sprintf(c,"Accent            %s",colors[pref.theme]);
        sprintf(d,"Verify writes     %s",pref.verify?"On":"Off");
        sprintf(e,"Cover art         %s",pref.art?"On":"Off");
        sprintf(f,"Startup           %s",boots[pref.startup]);
        const char *items[]={a,b,c,d,e,f,"Save and return"};
        row=bzList("BREEZE SETTINGS",items,7,row);
        if(row<0 || row==6){persist();return;}
        if(!row)pref.clean=(pref.clean+1)%3;
        if(row==1)pref.speed=(pref.speed+1)%3;
        if(row==2)pref.theme=(pref.theme+1)%3;
        if(row==3)pref.verify^=1;
        if(row==4)pref.art^=1;
        if(row==5)pref.startup=(pref.startup+1)%5;
        apply();
    }
}
static int visibleEntry(const char *folder,const FILINFO *info){
    const char *s=info->fname;
    if((info->fattrib&(AM_HID|AM_SYS)) || *s=='.')return 0;
    return strcasecmp(s,"BREEZE") || (strcmp(folder,"/") && strcasecmp(folder,"/SAVER"));
}
// Keep bounded RAM use while making every directory entry reachable. Each
// part holds up to 256 folders and 512 files, naturally sorted within the part.
// For a saved path or the parent folder we locate its part on the first pass.
static void refreshFind(const char *target) {
    if(bzDemo)return;
    int selected=norpos<game_total_NOR?view[norpos]:-1;
    Check_NOR_flash();
    reorder(selected);
    if(f_chdir(currentpath)!=FR_OK){strcpy(currentpath,"/");f_chdir("/");sdPart=0;}
    for(;;) {
        DIR dir;FILINFO file;
        unsigned dirs=0,files=0,desired=sdPart;
        folder_total=game_total_SD=longNames=0;
        sdParts=1;
        if(f_opendir(&dir,currentpath)!=FR_OK){bzNotice("Cannot open folder","Check the microSD");return;}
        for(;;) {
            if(f_readdir(&dir,&file)!=FR_OK){bzNotice("Directory read failed","Check the microSD");break;}
            char *s=file.fname;
            if(!*s)break;
            if(!visibleEntry(currentpath,&file))continue;
            if(strlen(s)>=100){longNames++;continue;}
            int folder=file.fattrib&AM_DIR;
            unsigned part=folder?dirs++/MAX_folder:files++/MAX_files;
            if(part>=sdParts)sdParts=part+1;
            if(target && bzNameEqual(s,target))desired=part;
            if(part!=sdPart)continue;
            if(folder)strcpy(pFolder[folder_total++].filename,s);
            else {
                strcpy(pFilename_buffer[game_total_SD].filename,s);
                pFilename_buffer[game_total_SD++].filesize=file.fsize;
            }
        }
        f_closedir(&dir);
        if(desired>=sdParts)desired=sdParts-1; // Last entry in the last part was deleted.
        if(desired==sdPart)break;
        sdPart=desired;
        target=NULL;
    }
    Sort_folder(folder_total);Sort_file(game_total_SD);
}
static void refresh(void) {refreshFind(NULL);}
static void changePart(unsigned part,int last) {
    sdPart=part;
    refresh();
    unsigned total=folder_total+game_total_SD;
    sdpos=last && total ? total-1 : 0;
}
static void folderInfo(void) {
    char msg[48];
    Clear(0,0,240,160,BZ_BG,1);
    panel(6,10,228,140);
    sprintf(msg,"SD FOLDER    Part %u of %u",sdPart+1,sdParts);
    bzText(msg,12,19,bzAccent);
    bzText("Per part in SD directory order",12,40,BZ_INK);
    bzText("256 folders and 512 files",12,54,BZ_INK);
    sprintf(msg,"Names over 99 bytes skipped  %u",longNames);
    bzText(msg,12,75,longNames?BZ_GOLD:BZ_MUTED);
    if(sdParts>1)bzText("Left / Right at list ends",12,94,BZ_INK);
    bzText(sdParts>1?"A  Next part             B  Back":"B  Back",12,128,BZ_MUTED);
    for(;;) {
        unsigned k=bzPress();
        if(k&KEY_B)return;
        if(sdParts>1 && (k&KEY_A)){changePart((sdPart+1)%sdParts,0);return;}
    }
}
static int jump(const char *key,int *page) {
    if(*key=='#') {
        int n=installed(key+1);
        if(n<0)return 0;
        *page=NOR_list;reorder(n);return 1;
    }
    const char *s=strrchr(key,'/');
    if(!s || *key!='/' || s-key>=MAX_path_len)return 0;
    char old[MAX_path_len];strcpy(old,currentpath);
    unsigned oldPart=sdPart;
    size_t n=s-key?s-key:1;
    memcpy(currentpath,key,n);currentpath[n]=0;
    refreshFind(s+1);
    // If refresh fell back to /, a same-named file there is not this favorite.
    if(strlen(currentpath)==n && !memcmp(currentpath,key,n)) {
        for(unsigned i=folder_total;i<folder_total+game_total_SD;i++) {
            if(!bzNameEqual(item(SD_list,i),s+1))continue;
            sdpos=i;*page=SD_list;return 1;
        }
    }
    strcpy(currentpath,old);sdPart=oldPart;refresh();return 0;
}
static void recall(int recent,int *page) {
    const char *names[RECENTS];
    const char *keys[RECENTS];
    int n=0;
    for(int i=0;i<(recent?RECENTS:MAX_FAV);i++){
        const char *s=recent?pref.recent[i]:pref.favorites[i];
        if(!*s)continue;
        keys[n]=s;
        names[n]=recent?s:*s=='#'?s+1:strrchr(s,'/')+1;
        ++n;
    }
    if(!n){bzNotice(recent?"No recent launches":"No favorites yet",recent?"Play a game from NOR":"Use Start to add a favorite");return;}
    int k=bzList(recent?"RECENTLY PLAYED":"FAVORITES",names,n,0);
    if(k<0)return;
    char key[MAXPATH];
    snprintf(key,sizeof key,"%s%s",recent?"#":"",keys[k]);
    int inspect=strlen(names[k])>33;
    for(int i=0;i<n;i++)if(i!=k && bzNameEqual(names[i],names[k]))inspect=1;
    if(inspect && !bzConfirmFile(recent?"Open recent game?":"Open favorite?",NULL,key))return;
    if(!jump(key,page)){
        if(!recent && bzConfirmFile("Game missing","Remove this favorite?",key))toggle(key);
        else if(recent)bzNotice("No longer installed","Check NOR");
    }
}
// Keep search separate from the normal browser. A result resolves back to
// its original path before any game action, including delete or restore.
struct query {
    char text[25];
    unsigned system,status;
    int initial;
};
static int matches(const char *s,const struct query *q){
    unsigned type=Check_file_type((char*)s);
    if(type==255 || (q->system && type+1!=q->system))return 0;
    if(q->initial){
        if(nameChar(&s)!=q->initial)return 0;
    }else if(*q->text){
        size_t n=strlen(q->text);
        const char *end=strrchr(s,'.');
        while(end-s>=(int)n && strncasecmp(s,q->text,n))nameChar(&s);
        if(end-s<(int)n)return 0;
    }
    return 1;
}
#define BATCH 512
#define MARKS 256
typedef char Hit[100];
// The directory stays open for the entire search. FatFs cursors reference
// its filesystem window, never the temporary FILINFO. No writes while open.
struct search {
    Hit hits[2][BATCH];
    DIR mark[MARKS];
    int cached[2];
    u8 slots[MAX_NOR];
};
_Static_assert(sizeof(struct search)<=MAX_pReadCache_size,"search workspace");

// Scan once for the count and two result batches. For later misses start
// from the closest saved cursor, then stop as soon as the batch is filled.
static int collect(int page,const struct query *q,struct search *cache,DIR *dir,
                   unsigned batch,unsigned known){
    FILINFO info;
    unsigned mark=batch<MARKS?batch:MARKS-1;
    unsigned total=mark*BATCH;
    if(dir)*dir=cache->mark[mark];
    unsigned stop=known?(batch+1)*BATCH:2*BATCH;
    if(known && stop>known)stop=known;
    bzStatus("Searching...          B Cancel");
    for(unsigned i=0;;i++){
        const char *s;
        if(dir){
            if(!(i%16)){
                scanKeys();
                if(keysHeld()&KEY_B)return -2;
                if(i && !(i%256)){
                    char msg[36];
                    snprintf(msg,sizeof msg,"Found %u        B Cancel",total);
                    bzStatus(msg);
                }
            }
            if(f_readdir(dir,&info)!=FR_OK)return -1;
            s=info.fname;
            if(!*s)break;
            if((info.fattrib&(AM_DIR|AM_HID|AM_SYS)) || *s=='.' || strlen(s)>=100)continue;
        }else{
            if(i>=(page==NOR_list?game_total_NOR:game_total_SD))break;
            s=item(page,page==NOR_list?i:i+folder_total);
        }
        if(!matches(s,q))continue;
        if(page==SD_list && q->status && (installed(s)>=0)!=(q->status==1))continue;
        if(page==NOR_list)cache->slots[total]=view[i];
        if(total>=batch*BATCH && total<stop)
            strcpy(cache->hits[total/BATCH%2][total%BATCH],s);
        total++;
        if(known && total==stop)break;
        if(dir && !known && !(total%BATCH) && total/BATCH<MARKS)
            cache->mark[total/BATCH]=*dir;
    }
    if(known && total!=stop)return -1;
    cache->cached[batch%2]=batch;
    if(!known && total>BATCH)cache->cached[1]=1;
    return known?known:total;
}
static void inspectHit(const char *name){
    Clear(0,0,240,160,BZ_BG,1);
    panel(5,27,230,106);
    bzText("FULL FILENAME",12,36,bzAccent);
    for(int row=0;*name;row++){
        const char *start=name;
        while(*name && name-start<36){
            if((u8)*name>=0x81 && (u8)*name<=0xfe && name-start==35)break;
            nameChar(&name);
        }
        DrawHZText12((char*)start,name-start,12,57+row*14,BZ_INK,1);
    }
    bzText("B  Back to results",12,111,BZ_MUTED);
    while(!(bzPress()&(KEY_B|KEY_SELECT))){}
}
static unsigned resultKey(const char *s,int y){
    const char *p=s;
    unsigned pause=70;
    for(;;){
        VBlankIntrWait();scanKeys();
        unsigned k=keysDown()|(keysDownRepeat()&(KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT));
        if(k)return k;
        if(--pause==0){
            if(strlen(s)<=36){pause=70;continue;}
            if(strlen(p)<=36){p=s;pause=70;}
            else{
                nameChar(&p);
                pause=strlen(p)<=36?60:10;
            }
            Clear(5,y-1,230,14,bzAccent,1);
            DrawHZText12((char*)p,36,10,y,BZ_BG,1);
        }
    }
}
static int results(int page,const struct query *q){
    struct search *cache=(struct search*)pReadCache;
    DIR dir;
    int disk=page==SD_list && !bzDemo;
    if(disk){
        if(f_opendir(&dir,currentpath)!=FR_OK){bzNotice("Cannot open folder","Check the microSD");return 0;}
        cache->mark[0]=dir;
    }
    cache->cached[0]=cache->cached[1]=-1;
    int at=0,total=0,chosen=0;
    for(;;){
        int batch=at/BATCH;
        if(cache->cached[batch%2]!=batch){
            total=collect(page,q,cache,disk?&dir:NULL,batch,total);
            if(total<=0)break;
        }
        Hit *hits=cache->hits[batch%2];
        Clear(0,0,240,160,BZ_BG,1);
        char head[40];
        snprintf(head,sizeof head,"%s MATCHES   %d / %d",page==NOR_list?"NOR":"SD",at+1,total);
        bzText(head,9,5,bzAccent);
        for(int i=at/8*8;i<total && i<at/8*8+8;i++){
            int y=22+14*(i%8);
            if(i==at)Clear(5,y-1,230,14,bzAccent,1);
            DrawHZText12(hits[i%BATCH],36,10,y,i==at?BZ_BG:BZ_INK,1);
        }
        bzText("A Locate  Select Name  <> Page  B Edit",6,142,BZ_MUTED);
        unsigned k=resultKey(hits[at%BATCH],22+14*(at%8));
        if(k&KEY_B)break;
        if(k&KEY_SELECT){inspectHit(hits[at%BATCH]);continue;}
        if(k&KEY_A){chosen=1;break;}
        if(k&KEY_UP)at=at?at-1:total-1;
        if(k&KEY_DOWN)at=(at+1)%total;
        if(k&KEY_LEFT)at=at>=8?at-8:0;
        if(k&KEY_RIGHT)at=at+8<total?at+8:total-1;
    }
    if(disk)f_closedir(&dir);
    if(total==-2)releaseKeys();
    if(total==-1)bzNotice("Directory read failed","Check the microSD");
    if(!total)bzNotice("No games found","Try another name or filter");
    if(!chosen)return 0;
    if(page==NOR_list){reorder(cache->slots[at]);return 1;}
    // Copy before refreshing. Other browser operations reuse the scratch area.
    char key[MAXPATH];
    const char *target=cache->hits[at/BATCH%2][at%BATCH];
    int len=snprintf(key,sizeof key,"%s%s%s",currentpath,strcmp(currentpath,"/")?"/":"",target);
    if(len<0 || len>=MAXPATH || !jump(key,&page))
        bzNotice("File no longer found","Check the original folder");
    return 1;
}
// Recursive SD search. Keep the result pages below the artwork buffer
// (0x10000) so Locate can display a thumbnail and still return to results.
// End this lifetime before any other action can reuse pReadCache.
#define TREE_ROWS 6
#define TREE_BATCH (15*TREE_ROWS)
#define TREE_DEPTH (MAX_path_len/2+1)
struct treeResults {
    char root[MAX_path_len],paths[2][TREE_BATCH][MAXPATH];
    int cached[2],total,at;
    unsigned part,pos,skipped;
};
struct treeWalk {
    DIR dirs[TREE_DEPTH];
    char path[MAX_path_len];
    unsigned depth,folders,found,visited,skipped;
};
_Static_assert(sizeof(struct treeResults)<=0x10000,"tree result space");
_Static_assert(sizeof(struct treeWalk)+0x10000<=MAX_pReadCache_size,"tree traversal space");

static void closeWalk(struct treeWalk *w){
    while(w->depth)f_closedir(&w->dirs[--w->depth]);
}
static int startWalk(struct treeWalk *w,const char *root){
    closeWalk(w);
    strcpy(w->path,root);
    w->visited=w->skipped=w->found=0;
    if(f_opendir(w->dirs,root)!=FR_OK)return 0;
    w->folders=w->depth=1;
    return 1;
}
// Each step keeps the parent's cursor open and advances it before descent.
// The path length bounds depth even on a volume with cyclic directory links.
static int walkHit(struct treeWalk *w,const struct query *q,char *out){
    FILINFO info;
    while(w->depth){
        // libgba advances key repeat on each scanKeys(). Poll only B here
        // so a single D-pad tap cannot repeat while loading another batch.
        if(!(REG_KEYINPUT&KEY_B))return -2;
        if(!(w->visited++%128)){
            char msg[36];
            snprintf(msg,sizeof msg,"Dirs %u  Hits %u   B Cancel",w->folders,w->found);
            bzStatus(msg);
        }
        DIR *dir=&w->dirs[w->depth-1];
        if(f_readdir(dir,&info)!=FR_OK)return -1;
        char *s=info.fname;
        if(!*s){
            f_closedir(dir);w->depth--;
            if(w->depth){
                char *tail=strrchr(w->path,'/');
                tail[tail==w->path]=0;
            }
            continue;
        }
        if(!visibleEntry(w->path,&info))continue;
        if(strlen(s)>=100){w->skipped++;continue;}
        unsigned len=strlen(w->path),sep=len!=1;
        if(info.fattrib&AM_DIR){
            if(w->depth>=TREE_DEPTH || len+sep+strlen(s)>=sizeof w->path){
                w->skipped++;continue;
            }
            if(sep)w->path[len]='/';
            strcpy(w->path+len+sep,s);
            FRESULT r=f_opendir(&w->dirs[w->depth],w->path);
            if(r!=FR_OK){
                w->path[len]=0;
                if(r==FR_NO_PATH || r==FR_INVALID_NAME || r==FR_NOT_ENOUGH_CORE ||
                   r==FR_DENIED){w->skipped++;continue;}
                return -1;
            }
            w->depth++;w->folders++;
            continue;
        }
        if(!matches(s,q) || (q->status && (installed(s)>=0)!=(q->status==1)))continue;
        if(out){
            memcpy(out,w->path,len);
            if(sep)out[len]='/';
            strcpy(out+len+sep,s);
        }
        w->found++;
        return 1;
    }
    return 0;
}
// First pass counts matches and caches two batches. Subsequent forward
// misses continue the active walk. Backward misses can restart at the root.
static int treeBatch(struct treeResults *t,struct treeWalk *w,const struct query *q,int batch){
    unsigned first=batch*TREE_BATCH;
    int initial=!t->total;
    if(bzDemo){
        // The preview library has one directory and ten in-memory files.
        for(unsigned i=0;i<game_total_SD && t->total<TREE_BATCH;i++){
            const char *s=pFilename_buffer[i].filename;
            if(!matches(s,q) || (q->status && (installed(s)>=0)!=(q->status==1)))continue;
            snprintf(t->paths[0][t->total++],MAXPATH,"/%s",s);
        }
        t->cached[0]=0;
        return t->total;
    }
    if((!w->depth || w->found>first) && !startWalk(w,t->root))return -1;
    unsigned stop=initial?2*TREE_BATCH:first+TREE_BATCH;
    if(!initial && stop>t->total)stop=t->total;
    while(initial || w->found<stop){
        unsigned i=w->found;
        char *dest=i>=first && i<stop?t->paths[i/TREE_BATCH%2][i%TREE_BATCH]:NULL;
        int rc=walkHit(w,q,dest);
        if(rc<0)return rc;
        if(!rc){
            if(!initial)return -1;
            t->total=w->found;t->skipped=w->skipped;
            t->cached[1]=t->total>TREE_BATCH?1:-1;
            break;
        }
    }
    t->cached[batch%2]=batch;
    return t->total;
}
static void pathDetails(const char *key){
    const char *p=key;
    while(*p){
        Clear(0,0,240,160,BZ_BG,1);
        panel(5,4,230,152);
        bzText("FULL PATH",12,11,bzAccent);
        for(int row=0;*p && row<8;row++){
            const char *start=p;
            while(*p && p-start<36){
                if((u8)*p>=0x81 && (u8)*p<=0xfe && p-start==35)break;
                nameChar(&p);
            }
            DrawHZText12((char*)start,p-start,12,28+row*13,BZ_INK,1);
        }
        bzText(*p?"A More                   B Results":"B Results",12,137,BZ_MUTED);
        for(;;){
            unsigned k=bzPress();
            if(k&(KEY_B|KEY_SELECT))return;
            if(*p && (k&KEY_A))break;
        }
    }
}
static void treeLocation(const char *key){
    const char *end=strrchr(key,'/');
    char folder[MAX_path_len];
    unsigned n=end==key?1:end-key;
    memcpy(folder,key,n);folder[n]=0;
    const char *tail=folder;
    while(strlen(tail)>33)nameChar(&tail);
    if(tail!=folder)bzText("...",9,117,BZ_GOLD);
    bzText(tail,tail==folder?9:27,117,BZ_GOLD);
}
static int browseTree(const struct query *q,int resume){
    struct treeResults *t=(void*)pReadCache;
    struct treeWalk *w=(void*)(pReadCache+0x10000);
    w->depth=0;
    if(!resume){
        strcpy(t->root,currentpath);
        t->pos=sdpos;t->part=sdPart;
        t->at=t->total=t->skipped=0;
        t->cached[0]=t->cached[1]=-1;
    }
    for(;;){
        int at=t->at,batch=at/TREE_BATCH;
        if(t->cached[batch%2]!=batch){
            int rc=treeBatch(t,w,q,batch);
            if(rc<=0){
                closeWalk(w);
                if(rc==-2)releaseKeys();
                else if(rc==-1)bzNotice("Directory read failed","Check the microSD");
                else bzNotice("No games found",t->skipped?"Some entries were skipped":"Try another name or filter");
                break;
            }
        }
        char (*paths)[MAXPATH]=t->paths[batch%2];
        const char *key=paths[at%TREE_BATCH];
        Clear(0,0,240,160,BZ_BG,1);
        char head[40];
        snprintf(head,sizeof head,"TREE MATCHES   %d / %d",at+1,t->total);
        bzText(head,9,5,bzAccent);
        if(t->skipped)bzText("Partial",186,5,BZ_GOLD);
        int first=at/TREE_ROWS*TREE_ROWS;
        for(int i=first;i<t->total && i<first+TREE_ROWS;i++){
            int y=22+15*(i-first);
            if(i==at)Clear(5,y-1,230,14,bzAccent,1);
            DrawHZText12(strrchr(paths[i%TREE_BATCH],'/')+1,36,10,y,i==at?BZ_BG:BZ_INK,1);
        }
        treeLocation(key);
        bzText("A Locate  Select Path  <> Page  B Edit",6,142,BZ_MUTED);
        unsigned k=resultKey(strrchr(key,'/')+1,22+15*(at-first));
        if(k&KEY_B)break;
        if(k&KEY_SELECT){pathDetails(key);continue;}
        if(k&KEY_A){
            closeWalk(w);
            int page=SD_list;
            if(!jump(key,&page)){
                bzNotice("File no longer found","Check the original folder");
                break;
            }
            returnToHits=1;
            return 1;
        }
        if(k&KEY_UP)t->at=at?at-1:t->total-1;
        else if(k&KEY_DOWN)t->at=(at+1)%t->total;
        else if(k&KEY_LEFT)t->at=at>=TREE_ROWS?at-TREE_ROWS:0;
        else if(k&KEY_RIGHT)t->at=at+TREE_ROWS<t->total?at+TREE_ROWS:t->total-1;
    }
    closeWalk(w);
    if(resume){
        strcpy(currentpath,t->root);sdPart=t->part;sdpos=t->pos;
        refresh();
    }
    return 0;
}
static struct query saved[2];
static void findGames(int page){
    static const char keys[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    static const char *systems[]={"All","GBA","GBC","GB","NES"
#ifdef BREEZE_S8
        ,"GG","SMS"
#ifdef BREEZE_LYNX
        ,"LNX"
#endif
#endif
    };
    static const char *status[]={"All","Installed","Uninstalled"};
    struct query *q=&saved[page];
    int at=0;
    for(;;){
        Clear(0,0,240,160,BZ_BG,1);
        char line[40];
        snprintf(line,sizeof line,"%s   L System: %s",page==NOR_list?"NOR":"SD",systems[q->system]);
        bzText(line,6,3,bzAccent);
        if(page==SD_list){sprintf(line,"R %s",status[q->status]);bzText(line,154,3,BZ_GOLD);}
        panel(5,18,230,19);
        bzText(*q->text?q->text:"All titles",10,22,*q->text?BZ_INK:BZ_MUTED);
        for(int i=0;i<39;i++){
            int x=5+19*(i%12),y=39+17*(i/12),w=18;
            char cell[2]={0};
            const char *label;
            if(i<36){cell[0]=keys[i];label=cell;}
            else{x=5+76*(i-36);w=75;label=i==36?"Space":i==37?"Backspace":"Clear";}
            Clear(x,y,w,16,i==at?bzAccent:BZ_PANEL,1);
            bzText(label,x+(w-6*strlen(label))/2,y+2,i==at?BZ_BG:BZ_INK);
        }
        if(page==SD_list){
            Clear(5,108,227,15,at==39?bzAccent:BZ_PANEL,1);
            bzText(includeChildren?"[x] Include subfolders":"[ ] Include subfolders",10,109,at==39?BZ_BG:BZ_INK);
        }
        bzText("A Choose    Start Search    B Back",9,127,BZ_INK);
        bzText("Select  Jump to highlighted initial",9,142,BZ_MUTED);
        unsigned k=bzPress();
        if(k&KEY_B)return;
        if(k&KEY_L)q->system=(q->system+1)%(sizeof systems/sizeof *systems);
        if(page==SD_list && (k&KEY_R))q->status=(q->status+1)%3;
        if(at==39){
            if(k&KEY_A)includeChildren^=1;
            if(k&KEY_UP)at=36;
            if(k&KEY_DOWN)at=0;
        }else if(page==SD_list && (((k&KEY_UP) && at<12) || ((k&KEY_DOWN) && at>=36))){
            at=39;
        }else{
            if(k&KEY_LEFT)at=at>=36?36+(at-36+2)%3:at/12*12+(at+11)%12;
            if(k&KEY_RIGHT)at=at>=36?36+(at-36+1)%3:at/12*12+(at+1)%12;
            if(k&KEY_UP)at=at>=36?24+4*(at-36):at<12?36+at/4:at-12;
            if(k&KEY_DOWN)at=at>=36?4*(at-36):at>=24?36+(at-24)/4:at+12;
            if(k&KEY_A){
                size_t n=strlen(q->text);
                if(at==38)q->text[0]=0;
                else if(at==37){if(n)q->text[n-1]=0;}
                else if(n<sizeof q->text-1){q->text[n]=at==36?' ':keys[at];q->text[n+1]=0;}
            }
        }
        if((k&KEY_START) || ((k&KEY_SELECT) && at<36)){
            q->initial=((k&KEY_SELECT) && at<36)?keys[at]:0;
            if(page==SD_list && includeChildren){
                if(browseTree(q,0))return;
            }else if(results(page,q))return;
        }
    }
}
static void quick(int *page,unsigned idx,int count) {
    int game=count && (*page==NOR_list || idx>=folder_total) &&
        Check_file_type((char*)item(*page,idx))!=255;
    char key[MAXPATH]={0};
    if(game)game=full(key,*page,idx);
    int parts=*page==SD_list && (sdParts>1 || longNames);
    const char *choices[]={"Favorites","Recently played",
        !game?"Favorite unavailable":favorite(key)>=0?"Remove favorite":"Add favorite",
        "Save manager","NOR storage","Breeze settings","Search / filter / A-Z",
        *page==NOR_list?"NOR order / move":"About Breeze",
        *page==NOR_list?"About Breeze":longNames?"Folder limits / parts":"Next SD part"};
    int row=bzList("LIBRARY",choices,8+(parts || *page==NOR_list),0);
    if(row==8 && parts)folderInfo();
    if(row==6)findGames(*page);
    if(row==7 && *page==NOR_list)arrange();
    else if((row==7 && *page==SD_list) || (row==8 && !parts))bzHelp();
    if(row==0 || row==1)recall(row,page);
    if(game && row==2){toggle(key);reorder(view[norpos]);}
    if(row==3) {
        int sd=*page==SD_list;
        bzManager(game?item(*page,idx):NULL,game && !sd?view[idx]:-1,sd?(int)idx:-1,0);
        if(sd)refresh();
    }
    if(row==4){bzSpace();refresh();}
    if(row==5)options();
}
static void demoMenu(int page,int pos) {
    int row=0,fram=page==NOR_list && bzOwnsFram(pos);
    for(;;) {
        DrawPic(gImage_MENU,56,25,128,110,0,0,1);Show_MENU_btn();
        Show_MENU(row,page,0,0,0,fram);
        unsigned k=bzPress();
        if(k&KEY_B)return;
        int count=page==NOR_list?(fram?NOR_MODE_B:NOR_SAVES)+1:3;
        if(k&KEY_DOWN)row=(row+1)%count;
        if(k&KEY_UP)row=(row+count-1)%count;
        if(k&KEY_A){
            if(page==NOR_list && row>=NOR_SAVES){bzManager(pNorFS[pos].filename,pos,-1,row==NOR_MODE_B);return;}
            if(page==NOR_list && row==NOR_CHECK){bzCheckReads(pos);return;}
            if(!row && page==NOR_list)bzRecent(pNorFS[pos].filename);
            if(!row && page==SD_list){
                for(int i=0;i<=100;i+=5){bzWriteProgress(i,100);for(int j=0;j<3;j++)VBlankIntrWait();}
            }
            bzNotice("Preview only","No cartridge changes");return;
        }
    }
}
void bzBrowser(int demo) {
    bzDemo=demo;
    bzResetState();
    strcpy(currentpath,"/");
    int page=SD_list;
    if(!demo) {
        for(int i=0;i<2;i++){
            struct prefs *v=(void*)pReadCache;
            if(readPref(i,v) && v->sequence>pref.sequence)memcpy(&pref,v,sizeof pref);
        }
        refresh();
        if(!pref.startup && *pref.last)jump(pref.last,&page);
        if(pref.startup==2)page=NOR_list;
    }else{
        reorder(0);sdpos=5;
        strcpy(pref.favorites[0],"/Golden Sun (USA, Europe).gba");
        strcpy(pref.recent[0],pNorFS[0].filename);
    }
    apply();
    if(pref.startup>=3){
        recall(pref.startup==4,&page);
        releaseKeys();
    }
    int top=0,dirty=1;
    unsigned tick=0;
    for(;;){
        int count=page==NOR_list?game_total_NOR:folder_total+game_total_SD;
        u16 *pos=page==NOR_list?&norpos:&sdpos;
        if(*pos>=count)*pos=count?count-1:0;
        if(*pos<top)top=*pos;
        if(*pos>=top+ROWS)top=*pos-ROWS+1;
        if(top+ROWS>count)top=count>ROWS?count-ROWS:0;
        if(dirty){draw(page,*pos,top,count);dirty=0;tick=0;}
        VBlankIntrWait();scanKeys();tick++;
        unsigned down=keysDown(),k=down|keysDownRepeat();
        if(!k){
            if(tick%240==0)clockbar();
            if(count && tick>80 && !(tick%10))
                drawRow(page,*pos-top,*pos,1,page==SD_list && pref.art && *pos>=folder_total &&
                    !Check_file_type((char*)item(page,*pos)),(tick-80)/10);
            continue;
        }
        if(returnToHits){
            returnToHits=0;
            dirty=1;
            if(down&KEY_B){
                if(!browseTree(&saved[SD_list],1))findGames(SD_list);
                top=0;releaseKeys();continue;
            }
        }
        if(page==SD_list && sdParts>1) {
            if((k&KEY_LEFT) && !*pos && sdPart) {
                changePart(sdPart-1,1);dirty=1;continue;
            }
            if((k&KEY_RIGHT) && *pos+1==count && sdPart+1<sdParts) {
                changePart(sdPart+1,0);top=0;dirty=1;continue;
            }
        }
        int before=*pos;
        if(k&KEY_UP){if(*pos)(*pos)--;}
        else if(k&KEY_DOWN){if(*pos+1<count)(*pos)++;}
        else if(k&KEY_LEFT)*pos=*pos>ROWS?*pos-ROWS:0;
        else if((k&KEY_RIGHT)&&count)*pos=*pos+ROWS<count?*pos+ROWS:count-1;
        if(*pos!=before){
            if(*pos>=top && *pos<top+ROWS && (!pref.art || page==NOR_list)) {
                drawRow(page,before-top,before,0,0,0);
                drawRow(page,*pos-top,*pos,1,0,0);
                footer(page,*pos,count);
                tick=0;
            } else dirty=1;
            continue;
        }
        if(!down)continue;
        keysUp();
        dirty=1;
        if((down&KEY_START)&&(keysHeld()&KEY_L) && page==SD_list && count && *pos>=folder_total){
            if(!demo){SD_list_L_START(0,*pos,folder_total);refresh();}
        }else if(down&KEY_START){quick(&page,*pos,count);top=0;}
        else if(down&KEY_SELECT){beginEdit();pref.art^=1;persist();}
        else if(down&KEY_L){
            if(page==SD_list && !(keysHeld()&KEY_START)){
                while(keysHeld()&KEY_L){
                    VBlankIntrWait();scanKeys();
                    if(keysDown()&KEY_START){
                        if(!demo && count && *pos>=folder_total){SD_list_L_START(0,*pos,folder_total);refresh();}
                        goto again;
                    }
                }
                page=NOR_list;top=0;
            }
        }else if(down&KEY_R){
            if(page==NOR_list){page=SD_list;top=0;}
            else {
                do {VBlankIntrWait();scanKeys();}while(keysHeld()&KEY_R);
                for(;;){releaseKeys();bzHeader(SET_win);if(!Setting_window())break;bzHelp();}
            }
        }else if((down&KEY_B)&&page==SD_list && strcmp(currentpath,"/")){
            char old[MAX_path_len];strcpy(old,currentpath);
            char *p=strrchr(currentpath,'/');
            if(p)p[p==currentpath]=0;
            const char *name=strrchr(old,'/')+1;
            refreshFind(name);sdpos=0;
            for(u32 i=0;i<folder_total;i++)if(bzNameEqual(item(SD_list,i),name))sdpos=i;
        }else if((down&KEY_A)&&count){
            char key[MAXPATH];
            if(!full(key,page,*pos))continue;
            if(page==SD_list && *pos<folder_total){
                if(strlen(key)>=MAX_path_len || f_chdir(key)!=FR_OK){bzNotice("Cannot open folder","Check folder name and path");continue;}
                strcpy(currentpath,key);sdpos=top=sdPart=0;refresh();continue;
            }
            if(page==SD_list) {
                int cart=installed(item(page,*pos));
                if(cart>=0) {
                    int clean=!pNorFS[cart].have_patch && !pNorFS[cart].reserved1 &&
                              Check_file_type((char*)item(page,*pos))==0;
                    for(unsigned i=cart+1;i<game_total_NOR;i++)
                        if(bzNameEqual(pNorFS[i].filename,item(page,*pos)))clean=0;
                    const char *actions[]={"Go to game in NOR",clean?"Compare with this SD file":"Install with new name","Install with new name"};
                    int action=bzList("ALREADY INSTALLED",actions,2+clean,0);
                    if(action==1 && clean)bzCheckSD(cart,key);
                    if(action==1+clean && !demo){
                        if(bzSeparate(*pos,item(page,*pos))==2){page=NOR_list;top=0;}
                        refresh();
                    }
                    if(action==0){
                        page=NOR_list;reorder(cart);top=0;
                    }
                    continue;
                }
                if(strcmp(key,pref.last)){beginEdit();strcpy(pref.last,key);persist();}
                if(Check_file_type((char*)item(page,*pos))==255){
#ifdef BREEZE_LYNX
                    bzNotice("Unsupported file","GBA GB GBC NES GG SMS LNX");continue;
#elif defined(BREEZE_S8)
                    bzNotice("Unsupported file","Use GBA, GB, GBC, NES, GG or SMS");continue;
#else
                    bzNotice("Unsupported file","Choose a GBA, GB, GBC or NES file");continue;
#endif
                }
            }
            if(demo){demoMenu(page,page==NOR_list?view[*pos]:*pos);reorder(view[norpos]);}
            else if(page==SD_list){
                if(SD_list_MENU(0,*pos,0xbb)==2){page=NOR_list;top=0;}
                refresh();
                if(page==NOR_list){int i=installed(strrchr(key,'/')+1);reorder(i);}
            }else{NOR_list_MENU(0,view[*pos]);refresh();}
        }
again: releaseKeys();
    }
}
