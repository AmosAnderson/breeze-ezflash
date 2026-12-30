#include <gba.h>
#include <stdio.h>
#include <string.h>
#include "ezkernel.h"
#include "Ezcard_OP.h"
#include "NORflash_OP.h"
#include "draw.h"
#include "breeze.h"
#include "save_manager.h"

extern u32 Get_savefilesize(BYTE mode);
extern int bzAliasInstall(unsigned position,char *alias);
static const char *const folders[]={
    "/SAVER",SM_ROOT "/New",SM_ROOT "/Previous",SM_ROOT "/Interrupted",
    SM_SAFE,SM_ROOT "/1",SM_ROOT "/2",SM_ROOT "/3",SM_IMPORT,SM_SLOTS
};
// One modal at a time. Keep long paths off the small ARM stack.
static struct {
    char name[104],live[112],path[160],rows[6][112],key[104],set[52],label[17];
    char reportLine[256],scanPath[160],scanLive[112];
    FIL report;
    u32 expected;
    int index;
} ui EWRAM_BSS;

static u32 expectedSize(int index,const char *name) {
    if(index<0)return !strcasecmp(name+strlen(name)-4,".esv")?65536:BZ_UNKNOWN_SIZE;
    BYTE mode=pNorFS[index].savemode;
    if(!mode)return 0;
    if(pNorFS[index].reserved1)return 65536;
    switch(mode) {
        case 0x11:case 0x21:case 0x22:case 0x23:case 0x31:case 0x32:case 0x33:
            return Get_savefilesize(mode);
        default:return BZ_UNKNOWN_SIZE;
    }
}
static int match(const char *name) {
    char s[104];
    int found=-1;
    if(nor_error)return -1;
    for(unsigned i=0;i<game_total_NOR;i++) {
        if(bzSaveName(s,pNorFS[i].filename) && bzNameEqual(s,name)){
            if(found>=0)return -2;
            found=i;
        }
    }
    return found;
}
static void frame(const char *heading,const char *name) {
    Clear(0,0,240,160,BZ_BG,1);
    Clear(5,5,230,150,BZ_PANEL,1);
    Clear(5,5,230,2,bzAccent,1);
    bzText(heading,12,10,bzAccent);
    DrawHZText12((char*)name,35,12,24,BZ_INK,1);
}
static void describe(const char *what,const SaveInfo *a,int y,u32 expected,const char *name) {
    char line[60];
    if(a->state<0)sprintf(line,"%s  Read error / conflict",what);
    else if(!a->state)sprintf(line,"%s  Missing",what);
    else if(a->state==2)sprintf(line,"%s  Unsupported size",what);
    else sprintf(line,"%s %lu B  CRC32 %08lX",what,a->bytes,a->crc);
    bzText(line,12,y,a->state==1?BZ_INK:BZ_GOLD);
    if(a->state>0) {
        int d=a->date;
        if(d && ((d>>5)&15) && (d&31))sprintf(line,"%04d-%02d-%02d %02d:%02d",1980+(d>>9),(d>>5)&15,d&31,a->time>>11,(a->time>>5)&63);
        else if(a->state==2)sprintf(line,"%lu bytes",a->bytes);
        else strcpy(line,"Time unknown");
        if(a->state==2 || !smCompatible(name,a->bytes,expected))strcat(line,"  Size mismatch");
        else if(a->blank)strcat(line,"  Blank");
        bzText(line,12,y+13,BZ_MUTED);
    }
}
static int eligible(void) {
    return ui.index>=0 && bzOwnsFram(ui.index) && ui.expected && ui.expected!=BZ_UNKNOWN_SIZE &&
           match(ui.name)==ui.index;
}
static void health(void) {
    SaveInfo live;
    smInfo(ui.live,0,&live);
    int mask=bzDemo?0:smHistory(ui.name);
    frame("SAVE HEALTH",ui.name);
    char line[48];
    u32 n=ui.expected;
    if(n==BZ_UNKNOWN_SIZE)strcpy(line,"Expected size unverified");
    else if(!n)strcpy(line,"No save configured");
    else sprintf(line,"%s   %lu bytes",!strcasecmp(ui.name+strlen(ui.name)-4,".esv")?"Emulator":
                    n<=8192?"EEPROM":n==32768?"SRAM":"Flash",n);
    bzText(line,12,40,BZ_INK);
    describe("SD",&live,56,n,ui.name);
    sprintf(line,"Auto backups   1 %s   2 %s   3 %s",mask&2?"Y":"-",mask&4?"Y":"-",mask&8?"Y":"-");
    bzText(mask<0?"History unavailable":line,12,86,BZ_MUTED);
    bzText(bzDemo?"Preview only":smPending()?"Pending cartridge save":mask<0?"Check card or file names":
           mask&48?"Interrupted write detected":"No pending write detected",12,101,BZ_GOLD);
    bzText(eligible()?"Mode B eligible / owner unknown":"Mode B needs first NOR game",12,116,BZ_MUTED);
    bzText("B  Back",12,137,bzAccent);
    while(!(bzPress()&KEY_B)){}
}
static void exportOne(const char *src,const char *name) {
    if(!bzConfirmFile("Export a verified copy?","New folder in Breeze/Exports",src))return;
    int ok=smNewSet(ui.set) && smExport(src,ui.set,name);
    bzNotice(ok?"Export verified":"Export failed",ok?ui.set:"Check source and free space");
}
// Compare against exactly the destination that will be replaced.
static void preview(const char *source,const char *name,u32 expected,int toCart) {
    char dest[136];
    sprintf(dest,"/SAVER/%s",name);
    int cart=!source || toCart;
    if(cart && !eligible()){bzNotice("Mode B unavailable","Select first NOR game");return;}
    int history=bzDemo?0:smHistory(name);
    int previous=!toCart && history>0 && !(history&1) && (history&32);
    if(previous)sprintf(dest,SM_ROOT "/Previous/%s",name);
    SaveInfo a,b;
    smInfo(source,expected,&a);
    smInfo(toCart?NULL:dest,expected,&b);
    int same=a.state==1 && b.state==1 && a.bytes==b.bytes && a.crc==b.crc;
    int allow=history>=0 && (!same || previous) && a.state==1 && smCompatible(name,a.bytes,expected) &&
              (b.state==0 || b.state==1) && !smPending();
    frame(cart?"MODE B / OWNER UNKNOWN":"COMPARE SAVES",name);
    describe(!source?"Cart":toCart?"SD":"Source",&a,42,expected,name);
    describe(toCart?"Cart":previous?"Previous":"Live SD",&b,72,expected,name);
    bzText(previous?"Live missing / Previous found":same?"Matching size and CRC32":!allow?"Transfer unavailable":b.state?"Different / age unknown":"No current file",12,104,BZ_GOLD);
    bzText(expected==BZ_UNKNOWN_SIZE?"Game size unverified":toCart?"SD to cartridge":!source?"Cartridge to SD":"Source to live SD save",12,118,BZ_MUTED);
    bzText(allow?"A  Continue              B  Back":"B  Back",12,137,bzAccent);
    for(;;) {
        unsigned k=bzPress();
        if(k&KEY_B)return;
        if(allow && (k&KEY_A))break;
    }
    if(cart && !bzConfirmFile("Is this the right game?","Cart contents have no owner ID",name))return;
    if(source && !bzConfirmFile("Use this exact source?","Check game and revision",source))return;
    if(expected==BZ_UNKNOWN_SIZE && !bzConfirm("Game size unverified","Continue with this size?"))return;
    if(a.blank && !bzConfirm("Source appears blank","Use erased data?"))return;
    if(b.state && b.bytes!=a.bytes && !bzConfirm("Different save sizes","Preserve old file and replace?"))return;
    if(!bzConfirmFile(toCart?"Replace cartridge save?":"Write live SD save?",
        b.state?"Keep old copy in Safety":"Create new live file",name))return;
    int ok=smReplace(name,source,expected,ui.index,toCart,&a,&b);
    bzNotice(ok?"Transfer verified":"Transfer incomplete",ok?name:"Check Safety and Recovery");
}
static void modeB(void) {
    if(!eligible()){
        if(ui.index>=0 && bzOwnsFram(ui.index)){
            bzNotice("Mode B transfer unavailable","Check save mode and duplicate names");
            return;
        }
        bzNotice("Mode B needs first NOR game","Select its B badge in NOR");
        bzNotice("Changing Mode B games","Back up before removing first");
        bzNotice("Install in first free gap","Menu sorting has no effect");
        return;
    }
    const char *ops[]={"Compare / back up cart to SD","Compare / load SD to cart","Changing the Mode B game"};
    int i=bzList("MODE B SAVES",ops,3,0);
    if(i==0 || i==1)preview(i?ui.live:NULL,ui.name,ui.expected,i);
    if(i==2){
        bzNotice("First physical NOR slot","Back up before removing game");
        bzNotice("Install in first free gap","Menu sorting has no effect");
    }
}
static int keyboard(const char *heading) {
    static const char keys[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_";
    int p=0,n=0;
    ui.label[0]=0;
    for(;;){
        frame(heading,ui.label);
        for(int i=0;keys[i];i++){
            char c[2]={keys[i],0};
            int x=21+i%10*21,y=43+i/10*18;
            if(i==p)Clear(x-4,y-1,14,14,bzAccent,1);
            bzText(c,x,y,i==p?BZ_BG:BZ_INK);
        }
        bzText("A  Add   L  Erase   B  Cancel",12,120,BZ_INK);
        bzText("START  Accept    Max 16",12,136,BZ_MUTED);
        unsigned k=bzPress();
        if(k&KEY_B)return 0;
        if((k&KEY_START)&&n)return 1;
        if(k&KEY_RIGHT)p=(p+1)%38;
        if(k&KEY_LEFT)p=(p+37)%38;
        if(k&KEY_UP)p=p<10?p+30:p-10;
        if(k&KEY_DOWN)p=p>=30?p-30:p+10;
        if(p>37)p=37;
        if((k&KEY_L)&&n)n--;
        if((k&KEY_A)&&n<16)ui.label[n++]=keys[p];
        ui.label[n]=0;
    }
}
int bzSeparate(unsigned pos,const char *game) {
    if(bzDemo || !keyboard("NEW NOR TITLE"))return 0;
    const char *ext=strrchr(game,'.');
    if(!ext || strlen(ext)>4)return 0;
    sprintf(ui.path,"%s%s",ui.label,ext);
    if(!bzSaveName(ui.name,ui.path) || bzDuplicate(ui.path))return 0;
    int history=smHistory(ui.name);
    if(history<0){bzNotice("Save name conflict","Choose another title");return 0;}
    for(int j=1;j<=5;j++){
        int state=smSlot(ui.name,j,ui.scanPath);
        if(state<0){bzNotice("Slot name conflict","Choose another title");return 0;}
        history|=state;
    }
    if(!bzConfirmFile(history?"Reuse existing history?":"Install with new save name?",
                    "Original ROM stays on SD",ui.name))return 0;
    return bzAliasInstall(pos,ui.path);
}
static void slots(int manual) {
    const char *items[5];
    int at=0;
    for(;;) {
        int count=manual?5:3;
        for(int j=0;j<count;j++){
            int state;
            if(manual)state=smSlot(ui.name,j+1,ui.path);
            else {
                sprintf(ui.path,SM_ROOT "/%d/%s",j+1,ui.name);
                state=bzFileStatus(ui.path);
            }
            sprintf(ui.rows[j],"%d   %s",j+1,state<0?"Conflict":!state?"Empty":
                    manual?strrchr(ui.path,'/')+3:"Automatic backup");
            items[j]=ui.rows[j];
        }
        at=bzList(manual?"NAMED SLOTS":"AUTO BACKUPS",items,count,at);
        if(at<0)return;
        int exists=1;
        if(manual)exists=smSlot(ui.name,at+1,ui.path);
        else {
            sprintf(ui.path,SM_ROOT "/%d/%s",at+1,ui.name);
            if(bzFileStatus(ui.path)!=1)continue;
        }
        if(exists<0)continue;
        const char *ops[]={"Compare / restore","Export","Overwrite from live SD","Rename","Delete"};
        int op=exists?bzList("SNAPSHOT",ops,manual?5:2,0):2;
        if(op==0)preview(ui.path,ui.name,ui.expected,0);
        if(op==1)exportOne(ui.path,ui.name);
        if(op<2)continue;
        if(op!=4 && !keyboard("SLOT LABEL"))continue;
        if(op==2) {
            SaveInfo a;
            if(smInfo(ui.live,0,&a)!=1 || !smCompatible(ui.name,a.bytes,ui.expected)){
                bzNotice("Live save unavailable","Check name and size");continue;
            }
            if(a.blank && !bzConfirm("Live save looks blank","Store blank snapshot?"))continue;
        }
        if(!bzConfirmFile(op==4?"Delete this snapshot?":op==3?"Rename snapshot?":exists?"Overwrite snapshot?":"Save snapshot?",
             op==4?"Deletion is permanent":ui.label,exists?ui.path:ui.live))continue;
        if(!smEdit(ui.name,at+1,op-2,ui.label,ui.expected))bzNotice("Slot change failed","Check card and Safety");
    }
}

// Interrupted and Safety may append a collision counter to a raw save name.
static int decode(int dir,const char *leaf) {
    if(strlen(leaf)>104)return 0;
    char s[108];
    strcpy(s,leaf);
    if(dir==3 || dir==4){
        char *suffix=strrchr(s,'.');
        if(suffix && suffix[1] && strspn(suffix+1,"0123456789")==strlen(suffix+1))*suffix=0;
    }
    if(!smValid(s))return 0;
    strcpy(ui.key,s);
    return 1;
}
static void browse(int dir,int importing) {
    unsigned skip=0;
    for(;;) {
        DIR d;
        FILINFO st;
        FRESULT r=f_opendir(&d,folders[dir]);
        if(r!=FR_OK){
            if(dir==8 && r==FR_NO_PATH && bzConfirm("Create import folder?",SM_IMPORT)){
                if(!smFolder(SM_IMPORT))bzNotice("Cannot create folder","Check card");
            }else bzNotice(r==FR_NO_PATH?"Folder missing":"Cannot open folder",folders[dir]);
            return;
        }
        unsigned seen=0;
        int n=0,more=0;
        const char *items[8];
        while((r=f_readdir(&d,&st))==FR_OK && *st.fname){
            if(!!(st.fattrib&AM_DIR)!=(dir==9) || !decode(dir,st.fname))continue;
            if(importing && !smImportMatch(ui.key,ui.name))continue;
            if(seen++<skip)continue;
            if(n==6){more=1;break;}
            strcpy(ui.rows[n],st.fname);
            items[n]=ui.rows[n];
            n++;
        }
        if(f_closedir(&d)!=FR_OK || r!=FR_OK){bzNotice("Cannot scan folder",folders[dir]);return;}
        if(!n){bzNotice("No matching save files",folders[dir]);return;}
        if(more)items[n]="Next page";
        if(skip)items[n+more]="Previous page";
        int i=bzList(importing?"SELECT SOURCE":"RECOVERY FILES",items,n+more+!!skip,0);
        if(i<0)return;
        if(i>=n){if(more && i==n)skip+=6;else skip-=6;continue;}
        if(!decode(dir,items[i]))return;
        sprintf(ui.path,"%s/%s",folders[dir],items[i]);
        if(dir==9) {
            char old[104];
            strcpy(old,ui.name);
            u32 expected=ui.expected;
            strcpy(ui.name,ui.key);
            sprintf(ui.live,"/SAVER/%s",ui.name);
            ui.expected=expectedSize(match(ui.name),ui.name);
            slots(1);
            strcpy(ui.name,old);
            sprintf(ui.live,"/SAVER/%s",ui.name);
            ui.expected=expected;
            continue;
        }
        if(importing){preview(ui.path,ui.name,ui.expected,0);return;}
        int index=match(ui.key);
        u32 expected=expectedSize(index,ui.key);
        const char *ops[]={"Compare with live / restore","Export copy","View full path"};
        int op=bzList(index<0?"NO UNIQUE NOR MATCH":"NOR MATCH",ops,3,0);
        if(op==0)preview(ui.path,ui.key,expected,0);
        if(op==1)exportOne(ui.path,ui.key);
        if(op==2)bzConfirmFile("Save location","B returns",ui.path);
    }
}
static int reportText(const char *text) {
    UINT wrote;
    return f_write(&ui.report,text,strlen(text),&wrote)==FR_OK && wrote==strlen(text);
}
static int startReport(void) {
    if(!smFolder("/BREEZE"))return 0;
    for(int i=1;i<=999;i++){
        sprintf(ui.set,"/BREEZE/SAVE%03d.TXT",i);
        FRESULT r=f_open(&ui.report,ui.set,FA_CREATE_NEW|FA_WRITE);
        if(r!=FR_EXIST)return r==FR_OK;
    }
    return 0;
}
static void scan(int bulk,int report) {
    if(report && !bzConfirm("Write save report?","Includes filenames in /BREEZE"))return;
    if(bulk && !bzConfirm("Export all live saves?","Create a new verified set"))return;
    if((bulk && !smNewSet(ui.set)) || (report && !startReport())){
        bzNotice("Cannot create output","Check card and free space");return;
    }
    int count=0,bad=0,missing=0,orphan=0,ok=1,interrupted=0;
    if(report)ok=reportText("Breeze save scan / size, CRC32, status, path\r\n");
    bzStatus(bulk?"Exporting saves... B stops":"Scanning saves... B stops");
    for(int dir=0;ok && dir<(bulk?1:8);dir++){
        DIR d;
        FILINFO st;
        FRESULT r=f_opendir(&d,folders[dir]);
        if(r==FR_NO_PATH)continue;
        if(r!=FR_OK){ok=0;break;}
        while(ok && (r=f_readdir(&d,&st))==FR_OK && *st.fname) {
            if(!(REG_KEYINPUT&KEY_B)){ok=0;break;}
            if((st.fattrib&AM_DIR) || !decode(dir,st.fname))continue;
            sprintf(ui.scanPath,"%s/%s",folders[dir],st.fname);
            count++;
            if(bulk){
                if(!smExport(ui.scanPath,ui.set,ui.key))bad++;
                continue;
            }
            SaveInfo a;
            smInfo(ui.scanPath,0,&a);
            int index=match(ui.key);
            u32 expected=expectedSize(index,ui.key);
            int wrong=a.state!=1 || !smCompatible(ui.key,a.bytes,expected);
            sprintf(ui.scanLive,"/SAVER/%s",ui.key);
            int live=bzFileStatus(ui.scanLive);
            if(index<0)orphan++;
            if(!live)missing++;
            if(dir>=1 && dir<=3)interrupted++;
            if(wrong || a.blank || live<0)bad++;
            if(report){
                sprintf(ui.reportLine,"%lu %08lX %s%s%s%s%s %s\r\n",a.bytes,a.crc,
                    a.state<0?"READ_ERROR ":wrong?"SIZE ":a.blank?"BLANK ":expected==BZ_UNKNOWN_SIZE?"UNVERIFIED ":"OK ",
                    index<0?"NO_UNIQUE_NOR ":"",!live?"NO_LIVE ":live<0?"CONFLICT ":"",
                    dir>=1 && dir<=3?"INTERRUPTED ":"",a.date?"":"NO_DATE",ui.scanPath);
                ok=reportText(ui.reportLine);
            }
        }
        if(f_closedir(&d)!=FR_OK || r!=FR_OK)ok=0;
    }
    if(report){
        if(ok)ok=reportText("Scan complete\r\n");
        if(f_close(&ui.report)!=FR_OK)ok=0;
    }
    frame(bulk?"BULK EXPORT":"RECOVERY SCAN",report||bulk?ui.set:"Read only / counts by file");
    char line[52];
    sprintf(line,"%d file%s   %d %s",count,count==1?"":"s",bad,bulk?"failed":"need checks");
    bzText(line,12,46,BZ_INK);
    if(!bulk){
        sprintf(line,"%d without live save",missing);bzText(line,12,64,BZ_INK);
        sprintf(line,"%d without unique NOR match",orphan);bzText(line,12,80,BZ_INK);
        sprintf(line,"%d interrupted files",interrupted);bzText(line,12,96,BZ_INK);
    }
    bzText(!ok?"Stopped / output incomplete":bulk&&bad?"Partial export":"Complete",12,117,BZ_GOLD);
    bzText("B  Back",12,136,bzAccent);
    while(!(bzPress()&KEY_B)){}
}
static void recovery(void) {
    const char *items[]={"Scan save folders","Write scan report","Live saves","New / staged","Previous",
        "Interrupted","Safety copies","Automatic 1","Automatic 2","Automatic 3","Named slots by game"};
    int row=0;
    while((row=bzList("RECOVERY",items,11,row))>=0){
        if(row<2)scan(0,row);
        else browse(row==10?9:row-2,0);
    }
}
void bzManager(const char *game,int index,int sdPosition,int mode) {
    int selected=game && bzSaveName(ui.name,game);
    ui.index=index;
    if(!selected)ui.name[0]=0;
    if(selected){
        sprintf(ui.live,"/SAVER/%s",ui.name);
        ui.expected=expectedSize(index<0?match(ui.name):index,ui.name);
    }
    if(mode==1 && selected){modeB();return;}
    const char *ops[]={"Save health","Mode B saves","Named slots","Automatic backups",
        "Import from Breeze/Imports","Copy from another live save","Export live save","Recovery center","Export all live saves","Install with new name"};
    int first=selected?0:7,row=0;
    while((row=bzList("SAVE MANAGER",ops+first,9-first+(selected && sdPosition>=0),row))>=0){
        int action=row+first;
        if(bzDemo && action>1){bzNotice("Preview only","No card changes");continue;}
        switch(action){
            case 0:health();break;
            case 1:modeB();break;
            case 2:slots(1);break;
            case 3:slots(0);break;
            case 4:browse(8,1);break;
            case 5:browse(0,1);break;
            case 6:exportOne(ui.live,ui.name);break;
            case 7:recovery();break;
            case 8:scan(1,0);break;
            case 9:bzSeparate(sdPosition,game);return;
        }
    }
}
