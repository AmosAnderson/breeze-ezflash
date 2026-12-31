/* Modified by Breeze contributors from EZ-FLASH Air 1.06 (ceab997). */
#include <gba_interrupt.h>
#include <gba_input.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <gba_base.h>
#include <gba_dma.h>
#include <string.h>
#include <gba_systemcalls.h>

#include "ez_define.h"
#include "NORflash_OP.h"
#include "ezkernel.h"
#include "draw.h"
#include "lang.h"
#include "breeze.h"
#include "game_format.h"
#include "Ezcard_OP.h"
#include "GBApatch.h"
//#define DEBUG

extern FM_NOR_FS pNorFS[MAX_NOR]EWRAM_BSS;
extern u8 pReadCache [MAX_pReadCache_size]EWRAM_BSS;
extern u32 gl_currentpage;
extern u32 gl_norOffset;
extern FIL gfile;
extern u32 game_total_NOR;

extern u8 NOR_FAT_buffer[NOR_FAT_SIZE]EWRAM_BSS;
//---------------------------------------------------------------
void IWRAM_CODE Chip_Reset()
{
	u16 savedIME = REG_IME;
	REG_IME = 0;
	SetRompage_MODE(0x8000,SYSTEM_MODE_OS);//select flash1
	*((vu16 *)(FlashBase_S98)) = 0xF0 ;
	SetRompage_MODE(0x0000,SYSTEM_MODE_OS);//select flash0
	*((vu16 *)(FlashBase_S98)) = 0xF0 ;
	REG_IME = savedIME;
}
//---------------------------------------------------------------
int IWRAM_CODE Block_Erase(u32 blockAdd)
{
	u16 savedIME = REG_IME;
	REG_IME = 0;
    int ok=1;
    u16 page;
	u32 Address;
	u32 loop;

	page=gl_currentpage;
	Address=blockAdd;
	while(Address>=0x800000)
	{
		Address-=0x800000;
		page+=0x1000;
		
		
	}

	SetRompage_MODE(page,SYSTEM_MODE_OS);
	//u16 norid = Read_S98NOR_ID();

	if((blockAdd==0) || (blockAdd==0x3FE0000)   || (blockAdd==0x4000000) || (blockAdd==0x7FE0000) )
	{
		//Address=blockAdd;
		for(loop=0;loop<0x20000;loop+=0x8000)
		{
			*((vu16 *)(FlashBase_S98+0x555*2)) = 0xAA ;
			*((vu16 *)(FlashBase_S98+0x2AA*2)) = 0x55 ;
			*((vu16 *)(FlashBase_S98+0x555*2)) = 0x80 ;
			*((vu16 *)(FlashBase_S98+0x555*2)) = 0xAA ;
			*((vu16 *)(FlashBase_S98+0x2AA*2)) = 0x55 ;
			*((vu16 *)(FlashBase_S98+Address+loop)) = 0x30 ;
            if(!FlashReady((vu16*)(FlashBase_S98+Address+loop),0xffff,NOR_ERASE,blockAdd+loop)) { ok=0; break; }
		}
	}
	else
	{
		loop=Address;

		*((vu16 *)(FlashBase_S98+0x555*2)) = 0xAA ;
		*((vu16 *)(FlashBase_S98+0x2AA*2)) = 0x55 ;
		*((vu16 *)(FlashBase_S98+0x555*2)) = 0x80 ;
		*((vu16 *)(FlashBase_S98+0x555*2)) = 0xAA ;
		*((vu16 *)(FlashBase_S98+0x2AA*2)) = 0x55 ;
		*((vu16 *)(FlashBase_S98+loop)) = 0x30 ;
        ok=FlashReady((vu16*)(FlashBase_S98+loop),0xffff,NOR_ERASE,blockAdd);
	}
    if(!ok) *((vu16*)FlashBase_S98)=0xf0;
	SetRompage_MODE(gl_currentpage,SYSTEM_MODE_OS);
	REG_IME = savedIME;
    return ok;
}
//---------------------------------------------------------------
//---------------------------------------------------------------
u32 IWRAM_CODE FormatNor(void)
{
	char msg[128];
	Clear(9,46,222,70,BZ_PANEL,1);
    bzText("Erase all NOR games?",17,56,BZ_ERR);
    bzText("Hold Select and press Start",17,74,BZ_INK);
    bzText("B  Cancel",17,94,BZ_MUTED);
	
	u32 blocknum;
	
	while(1)
	{
		delay(500);
		scanKeys();
		u16 keys = keysDown();
		if ((keys & KEY_START) && (keysHeld() & KEY_SELECT)) {
            memset(pNorFS,0,sizeof pNorFS);
            memset(NOR_FAT_buffer,0,NOR_FAT_SIZE);
            if(!CommitCatalog()) { bzNotice("Format failed","Check NOR storage"); return 0; }
			for(blocknum=First_game_address;blocknum<NOR_end_address;blocknum+=0x20000)
			{		
				sprintf(msg,"%luMb/%luMb",(blocknum)/0x20000,NOR_end_address/0x20000);
				//Clear(70+54,160-15,100,15,gl_color_cheat_black,1);
				//DrawHZText12(msg,0,70+54,160-15,gl_color_text,1);
				DrawPic((u16*)(gImage_MENU+78*128*2), 56, 90+13, 128, 13, 0, 0, 1);//show menu pic
				DrawHZText12(msg,0,60,90+13,gl_color_text,1);
                if(!Block_Erase(blocknum)) { bzNotice("Erase incomplete","Check cartridge"); return 0; }
			}		
			memset(pNorFS,00,sizeof(FM_NOR_FS)*MAX_NOR);
			return 1;
		}
		else if(keys & KEY_B) {
			return 0;
		}
	}
}
//---------------------------------------------------------------
// --------------------------------------------------------------------
void IWRAM_CODE Set_NOR_status(u16  status)
{
	*(u16 *)0x9fe0000 = 0xd200;
	*(u16 *)0x8000000 = 0x1500;
	*(u16 *)0x8020000 = 0xd200;
	*(u16 *)0x8040000 = 0x1500;
	*(u16 *)0x9820000 = status;
	*(u16 *)0x9fc0000 = 0x1500;
}
// --------------------------------------------------------------------
int IWRAM_CODE WriteFlash_with64word(u32 address,u8 *buffer,u32 size)
{
	u16 savedIME = REG_IME;
	REG_IME = 0;
    int ok=1;
    u16 page;
	register u32 loopwrite ;
	vu16* buf = (vu16*)buffer ;
	u32 i;

    u32 start=address;
	Chip_Reset();
	page=gl_currentpage;
	while(address>=0x800000)
	{
		address-=0x800000;
		page+=0x1000;
	}
	SetRompage_MODE(page,SYSTEM_MODE_OS);

	//
	for(loopwrite=0;loopwrite<(size/64);loopwrite++)
	{
		*((vu16 *)(FlashBase_S98+0x555*2)) = 0xAA ;
		*((vu16 *)(FlashBase_S98+0x2AA*2)) = 0x55 ;
		*((vu16 *)(FlashBase_S98+address+loopwrite*64)) = 0x25;
		*((vu16 *)(FlashBase_S98+address+loopwrite*64)) = 31;
		//Set_NOR_status(1);
		for(i=0;i<=31;i++)
		{
			*((vu16 *)(FlashBase_S98+address+loopwrite*64 +2*i )) = buf[loopwrite*32+i];
		}	
		//Set_NOR_status(0);
		*((vu16 *)(FlashBase_S98+address+loopwrite*64)) = 0x29;
        // Buffered programming reports status at the last loaded word.
        u32 last=loopwrite*64+62;
        if(!FlashReady((vu16*)(FlashBase_S98+address+last),buf[loopwrite*32+31],
                       NOR_BUFFER,start+last)) {
            ok=0;
            *((vu16*)(FlashBase_S98+0x555*2))=0xaa;
            *((vu16*)(FlashBase_S98+0x2aa*2))=0x55;
            *((vu16*)(FlashBase_S98+0x555*2))=0xf0;
            break;
        }
		
		//DelayMicroseconds(50);
		
	}
	SetRompage_MODE(gl_currentpage,SYSTEM_MODE_OS);
	REG_IME = savedIME;
    return ok;
}

const char *nor_error;

static u32 invalid_catalog(const char *reason)
{
    nor_error = reason;
    game_total_NOR = 0;
    return 0;
}

// Optional trailer after the original sealed FW5 directory. Never derive
// reference values from NOR. One bit per physical page marks known CRCs.
#define REFS_V1 0x31525a42u
typedef struct {
    u32 directory;
    u32 pages[NOR_FAT_SIZE];
    u8 known[NOR_FAT_SIZE/8];
    u32 checksum,magic;
} References;
static References refs EWRAM_BSS;
// Catalog validation finishes before either installer prepares page CRCs.
static union {
    References mirror;
    u32 prepared[512]; // 64 MiB maximum native image
} scratch EWRAM_BSS;

void NorInstallPage(u32 offset) {
    scratch.prepared[offset>>17]=crc32(pReadCache,MAX_pReadCache_size);
}
void NorFinishReference(u32 index) {
    unsigned first=pNorFS[index].rompage-(First_game_address>>17);
    unsigned count=pNorFS[index].filesize>>17;
    if(first>=NOR_FAT_SIZE || count>NOR_FAT_SIZE-first || count>512)return;
    for(unsigned i=0;i<count;i++) {
        unsigned p=first+i;
        refs.pages[p]=scratch.prepared[i];
        refs.known[p/8]|=1u<<(p%8);
    }
}
const u32 *NorReference(u32 index) {
    if(nor_error || index>=game_total_NOR || index>=MAX_NOR)return NULL;
    unsigned first=pNorFS[index].rompage-(First_game_address>>17);
    unsigned count=pNorFS[index].filesize>>17;
    if(first>=NOR_FAT_SIZE || !count || count>NOR_FAT_SIZE-first)return NULL;
    for(unsigned p=first;p<first+count;p++)
        if(!(refs.known[p/8]&(1u<<(p%8))))return NULL;
    return refs.pages+first;
}

typedef struct {
    FM_NOR_FS entries[MAX_NOR];
    u32 checksum;
    u32 magic;
    References reference;
} Catalog;
typedef struct {
    u8 map[NOR_FAT_SIZE];
    Catalog copy;
} Journal;
_Static_assert(sizeof(Journal)<=0x20000 && offsetof(Journal,copy)==NOR_FAT_SIZE,"FW5 layout");
#define CATALOG_V1 0x31435a42u
#define PRIMARY ((const volatile Catalog *)(FlashBase_S98+NOR_info_offset))
#define MIRROR ((const volatile Journal *)(FlashBase_S98+NOR_FAT_offset))

static int loadRefs(References *r,const volatile References *flash,u32 directory) {
    if(flash->magic!=REFS_V1)return 0;
    for(unsigned i=0;i<sizeof *r/2;i++)
        ((u16*)r)[i]=((const vu16*)flash)[i];
    return r->magic==REFS_V1 && r->directory==directory &&
           r->checksum==crc32((u8*)r,offsetof(References,checksum));
}

// The FW5 directory seal precedes the optional trailer. A torn trailer
// must not discard the other copy or trigger a write while browsing.
static void readRefs(u32 directory,int usePrimary,int useMirror) {
    int primary=usePrimary && loadRefs(&refs,&PRIMARY->reference,directory);
    int mirror=useMirror && loadRefs(&scratch.mirror,&MIRROR->copy.reference,directory);
    if(!primary && mirror)refs=scratch.mirror;
    else if(!primary || (mirror && memcmp(&refs,&scratch.mirror,sizeof refs)))
        memset(&refs,0,sizeof refs);
}

static u16 firstMode(void)
{
    for(unsigned i=0;i<MAX_NOR;i++)
        if(pNorFS[i].rompage==(First_game_address>>17))
            return pNorFS[i].reserved1 ? 0x10 : pNorFS[i].savemode;
    return 0;
}

static int syncMode(void)
{
    u16 settings[256];
    u16 mode=firstMode();
    if(Read_SET_info(address_saveMODE)!=mode) {
        for(unsigned i=0;i<256;i++) settings[i]=Read_SET_info(i);
        settings[address_saveMODE]=mode;
        if(!Save_SET_info(settings,sizeof settings)) return 0;
    }
    return 1;
}

// Match against an already checksummed directory. Read actual flash words,
// not just its footer. The emulator installer may be using pReadCache.
static int sameCatalog(const volatile Catalog *flash,const FM_NOR_FS *entries,u32 sum)
{
    if(flash->magic!=CATALOG_V1 || flash->checksum!=sum) return 0;
    const vu16 *src=(const vu16*)flash->entries;
    const u16 *expected=(const u16*)entries;
    for(unsigned i=0;i<sizeof pNorFS/2;i++)
        if(src[i]!=expected[i]) return 0;
    return 1;
}

// Write the complete new state to the map sector FIRST. A valid mirror
// takes precedence until settings and the primary directory catch up.
// Only use the scratch buffer after the last game block has been written.
int CommitCatalog(void)
{
    Journal *j=(Journal*)pReadCache;
    memcpy(j->map,NOR_FAT_buffer,sizeof j->map);
    memcpy(j->copy.entries,pNorFS,sizeof pNorFS);
    j->copy.checksum=crc32((u8*)pNorFS,sizeof pNorFS);
    j->copy.magic=CATALOG_V1;
    for(unsigned p=0;p<NOR_FAT_SIZE;p++)if(!NOR_FAT_buffer[p]){
        refs.known[p/8]&=~(1u<<(p%8));
        refs.pages[p]=0;
    }
    refs.directory=j->copy.checksum;
    refs.checksum=crc32((u8*)&refs,offsetof(References,checksum));
    refs.magic=REFS_V1;
    j->copy.reference=refs;
    return Save_info_2_NOR(NOR_FAT_offset,(u16*)j,sizeof *j) && syncMode() &&
           Save_info_2_NOR(NOR_info_offset,(u16*)&j->copy,sizeof j->copy);
}

static int parseCatalog(int rebuild,int legacy)
{
    u8 used[NOR_FAT_SIZE] = {0};
    nor_error = NULL;
    game_total_NOR = 0;
    gl_norOffset = First_game_address;

    for (u32 i = 0; i < MAX_NOR; ++i) {
        FM_NOR_FS item = pNorFS[i];
        if ((!item.rompage && !item.filesize && !item.filename[0]) ||
            (item.rompage == 0xffff && item.filesize == 0xffffffff &&
             (u8)item.filename[0] == 0xff)) continue;

        u32 first = (u32)item.rompage - (First_game_address >> 17);
        u32 pages = item.filesize >> 17;
        if (first >= NOR_FAT_SIZE || !pages || pages > NOR_FAT_SIZE - first ||
            (item.rompage & 1) || (item.filesize & 0x3ffff) || !item.filename[0] ||
            !bzEntryValid(&item))
            return invalid_catalog("Invalid NOR entry");
        for (u32 n = first; n < first + pages; ++n) {
            if (used[n]) return invalid_catalog("Overlapping NOR entries");
            used[n] = 0xff;
        }

        // Keep physical order for Mode B, without rewriting the directory.
        u32 j = game_total_NOR++;
        while (j && pNorFS[j - 1].rompage > item.rompage) {
            pNorFS[j] = pNorFS[j - 1];
            --j;
        }
        pNorFS[j] = item;
        gl_norOffset += item.filesize;
    }
    // Without a seal, an occupied page with no owner can indicate a lost
    // directory entry. Never make that page available during map repair.
    if(legacy)
        for(unsigned i=0;i<NOR_FAT_SIZE;i++)
            if(NOR_FAT_buffer[i] && !used[i]) return invalid_catalog("Unclaimed NOR pages");
    if(rebuild) memcpy(NOR_FAT_buffer,used,sizeof used);
    else if (memcmp(used, NOR_FAT_buffer, sizeof used))
        return invalid_catalog("NOR map mismatch");
    memset(pNorFS + game_total_NOR, 0, (MAX_NOR - game_total_NOR) * sizeof *pNorFS);
    return 1;
}

u32 Check_NOR_flash(void)
{
    memset(&refs,0,sizeof refs);
    Read_NORgame_info();
    Read_NOR_FAT_info();
    int sealed=PRIMARY->magic==CATALOG_V1 || MIRROR->copy.magic==CATALOG_V1;
    if(sealed) {
        u32 sum=crc32((u8*)pNorFS,sizeof pNorFS);
        if(PRIMARY->magic!=CATALOG_V1 || PRIMARY->checksum!=sum ||
           !sameCatalog(&MIRROR->copy,pNorFS,sum))
            return invalid_catalog("NOR recovery needed");
        readRefs(sum,1,1);
    }
    if(!parseCatalog(0,!sealed)) return 0;
    int owner=game_total_NOR && pNorFS[0].rompage==(First_game_address>>17);
    if((sealed || owner) && Read_SET_info(address_saveMODE)!=firstMode())
        return invalid_catalog("Mode B sync needed");
    return 1;
}

static int IWRAM_CODE __attribute__((noinline,noclone)) headerPresent(u32 address)
{
    u16 ime=REG_IME;
    REG_IME=0;
    SetRompage_MODE(gl_currentpage+((address>>23)<<12),SYSTEM_MODE_OS);
    vu16 *rom=(vu16*)(FlashBase_S98+(address&0x7fffff));
    int ok=bzHeaderPresent(rom[0],rom[1],(u8)rom[0xb2/2]);
    SetRompage_MODE(gl_currentpage,SYSTEM_MODE_OS);
    REG_IME=ime;
    return ok;
}

// Invoked only after confirmation. Never erase the sole verified copy.
int RepairCatalog(void)
{
    if(Read_S98NOR_ID()!=NOR_ID) return 0;
    Journal *j=(Journal*)pReadCache;
    for(unsigned i=0;i<sizeof *j/2;i++)
        ((u16*)j)[i]=((const vu16*)MIRROR)[i];
    int mirror=j->copy.magic==CATALOG_V1 &&
        j->copy.checksum==crc32((u8*)j->copy.entries,sizeof pNorFS);
    int legacy=0, primary=0;
    if(mirror) {
        primary=sameCatalog(PRIMARY,j->copy.entries,j->copy.checksum);
        memcpy(pNorFS,j->copy.entries,sizeof pNorFS);
    } else {
        Read_NORgame_info();
        legacy=PRIMARY->magic!=CATALOG_V1;
        if(!legacy) {
            u32 sum=crc32((u8*)pNorFS,sizeof pNorFS);
            if(PRIMARY->checksum!=sum) return 0;
            // Preserve the verified order before parseCatalog sorts for display.
            memcpy(j->copy.entries,pNorFS,sizeof pNorFS);
            j->copy.checksum=sum;
            j->copy.magic=CATALOG_V1;
            primary=1;
        } else {
            if(MIRROR->copy.magic==CATALOG_V1) return 0;
            // A partially erased legacy directory has no checksum. Never
            // infer that a missing entry means its blocks can be reused.
            for(unsigned i=0;i<MAX_NOR;i++) {
                const FM_NOR_FS *item=&pNorFS[i];
                if(item->filename[0]) continue;
                const u8 *bytes=(const u8*)item;
                for(unsigned j=0;j<sizeof *item;j++) if(bytes[j]) return 0;
            }
        }
    }
    memcpy(NOR_FAT_buffer,j->map,NOR_FAT_SIZE);
    if(!parseCatalog(1,legacy) || (legacy && !game_total_NOR)) return 0;
    for(unsigned i=0;i<game_total_NOR;i++)
        if(!headerPresent((u32)pNorFS[i].rompage<<17)) return 0;
    int mapChanged=memcmp(j->map,NOR_FAT_buffer,NOR_FAT_SIZE)!=0;
    if(legacy) {
        memset(&refs,0,sizeof refs);
        return mapChanged ? CommitCatalog() : syncMode();
    }
    readRefs(j->copy.checksum,primary,mirror);
    if(refs.magic==REFS_V1)j->copy.reference=refs;
    else if(!mirror || !primary)memset(&j->copy.reference,0xff,sizeof refs);
    if(!syncMode()) return 0;
    if(!primary && !Save_info_2_NOR(NOR_info_offset,(u16*)&j->copy,sizeof j->copy))
        return 0;
    if(mirror && !mapChanged) return 1;
    // The sealed primary is now safe even if rebuilding the map fails.
    memcpy(j->map,NOR_FAT_buffer,NOR_FAT_SIZE);
    return Save_info_2_NOR(NOR_FAT_offset,(u16*)j,sizeof *j);
}

u32 Find_NOR_space(u32 needsize)
{
    if (nor_error || game_total_NOR >= MAX_NOR || !needsize ||
        (needsize & 0x3ffff)) return 0;
    u32 pages = needsize >> 17, run = 0;
    // Bit zero of the page register is the OS/game mode selector.
    for (u32 i = 0; i + 1 < NOR_FAT_SIZE; i += 2) {
        run = NOR_FAT_buffer[i] || NOR_FAT_buffer[i+1] ? 0 : run + 2;
        if (run == pages) {
            u32 first = i + 2 - pages;
            memset(NOR_FAT_buffer + first, 0xff, pages);
            return First_game_address + (first << 17);
        }
    }
    return 0;
}

u32 IWRAM_CODE Loadfile2NOR(TCHAR *filename, u32 NORaddress,u16 have_patch,u8 SAVEMODE)
{
	u32 res;
	UINT ret;
	u32 filesize;
	u32 fileneedsize;
	
	u32 blocknum;
	FM_NOR_FS tmpNorFS = {0};
	u16 header[0xc0/2];
	//char flag[4];
	u16 flag_64MBrom=0;
	
	//u16 readdata;
	u32 writeSize;
	
    norFailure.operation=NOR_NONE;
    // Reject metadata the catalog reader would refuse after installation.
    if(bzStoredType(filename)!=0 || have_patch>1 ||
       !bzNativeModeValid(SAVEMODE))return 1;
	u16 norid = Read_S98NOR_ID();
	if(norid == NOR_ID)//S98
	{
		res = f_open(&gfile, filename, FA_READ);
		if(res != FR_OK)
				return 1;
		
        if (f_size(&gfile) < 0xc0 || f_size(&gfile) > 0x4000000 ||
            strlen(filename) >= sizeof tmpNorFS.filename ||
            f_read(&gfile, header, sizeof header, &ret) != FR_OK || ret != sizeof header) {
            f_close(&gfile);
            return 1;
        }
        filesize = f_size(&gfile);
        if(!bzHeaderPresent(header[0],header[1],(u8)header[0xb2/2])) {
            f_close(&gfile);
            return 14;
        }
        memcpy(tmpNorFS.gamename,header+0xa0/2,0x10);
        writeSize = filesize;
        if (have_patch) {
            u32 start = (filesize - 1) & ~0x1ffffu;
            UINT want = filesize - start, done;
            if (f_lseek(&gfile,start) != FR_OK ||
                f_read(&gfile,pReadCache,want,&done) != FR_OK || done != want) {
                f_close(&gfile);
                return 1;
            }
            if (!PlanNorPatch(pReadCache,filesize,SAVEMODE,&writeSize)) {
                f_close(&gfile);
                return 5;
            }
            int status=CheckNorIrq(&gfile,filesize);
            if(status) { f_close(&gfile); return status; }
        }
        if (f_lseek(&gfile,0) != FR_OK) { f_close(&gfile); return 1; }
        fileneedsize = (writeSize + 0x3ffff) & ~0x3ffffu;

		if (!Check_NOR_flash()) { f_close(&gfile); return 3; }
		u32 Write2Addr = Find_NOR_space(fileneedsize);
		if (!Write2Addr) { f_close(&gfile); return 2; }
				
		/*if(	fileneedsize > (0x8000000-NORaddress)){ //1Gbit flash
			return 2; //Not enough NOR space 
		}*/
		
		tmpNorFS.rompage = Write2Addr >> 17;
			
		tmpNorFS.filesize = fileneedsize;
		tmpNorFS.have_patch = have_patch;
		//tmpNorFS.have_RTS = gl_rts_on;
		tmpNorFS.is_64MBrom = flag_64MBrom;
		tmpNorFS.savemode = SAVEMODE;
		tmpNorFS.reserved1 = 0;//is_EMU;
		
		sprintf(tmpNorFS.filename,"%s",filename);
		dmaCopy(&tmpNorFS,&pNorFS[game_total_NOR], sizeof(FM_NOR_FS));
 		//DEBUG_printf("44");
		Clear(60,160-15,120,15,gl_color_cheat_black,1);	
		DrawHZText12(gl_writing,0,70,160-15,gl_color_text,1);	


		Chip_Reset();		
	
        // Allocation is in 256 KiB units. Program each required 128 KiB
        // page, including a patch-only page even if it fits in the last unit.
        for (blocknum=0; blocknum<writeSize; blocknum+=0x20000) {
            bzWriteProgress(blocknum,writeSize);
            UINT want = blocknum < filesize ? filesize - blocknum : 0;
            if (want > 0x20000) want = 0x20000;
            if (want) {
                res=f_read(&gfile,pReadCache,want,&ret);
                if(res!=FR_OK || ret!=want) {
                    norFailure=(NorFailure){NOR_SD_READ,NOR_MISMATCH,blocknum,0,res};
                    f_close(&gfile);
                    return 1;
                }
            }
            if (want < 0x20000) memset(pReadCache + want, 0xff, 0x20000 - want);
			
			
			if(have_patch){
				if((gl_reset_on==1) || (gl_cheat_on==1))		    
				{
					PatchInternal((u32*)pReadCache,want,blocknum);
					GBApatch_NOR((u32*)pReadCache,0x20000,blocknum);//some nes need check				
				}
			}
			else{
				GBApatch_Cleanrom_NOR((u32*)pReadCache,blocknum);
			}
            NorInstallPage(blocknum);
            if(!Block_Erase(blocknum+Write2Addr) ||
               !WriteFlash_with64word(blocknum+Write2Addr,pReadCache,0x20000)) {
                f_close(&gfile);
                return 4;
            }
            if(bzVerify() && !bzCompareBlock(blocknum+Write2Addr,pReadCache)){f_close(&gfile);return 4;}
			

		}
        f_close(&gfile);
        // A deleted game may leave data in the second half of the last
        // allocation. Expose erased bytes throughout the advertised size.
        if(blocknum<fileneedsize) {
            if(!Block_Erase(Write2Addr+blocknum)) return 4;
            memset(pReadCache,0xff,0x20000);
            NorInstallPage(blocknum);
            if(bzVerify() && !bzCompareBlock(Write2Addr+blocknum,pReadCache)) return 4;
        }
        bzWriteProgress(writeSize,writeSize);
        NorFinishReference(game_total_NOR);
        return CommitCatalog() ? 0 : 4;
	}		
	else
	{
        norFailure=(NorFailure){NOR_ID_CHECK,NOR_MISMATCH,0,NOR_ID,norid};
        return 1;
	}
}
//-----------------------------------------------------------

// Read a page twice through separate mappings. Only RAM-resident code
// may execute while mapped. Never call the UI or the installer here.
// A section attribute alone lets GCC inline this loop into ROM.
static int IWRAM_CODE __attribute__((noinline,noclone))
checkNorPage(u32 address,NorReadReport *r)
{
    const volatile u16 *rom=(const volatile u16 *)(FlashBase_S98+(address&0x7fffff));
    u16 *cache=(u16 *)pReadCache;
    u16 bank=gl_currentpage+((address>>23)<<12);
    u16 ime=REG_IME;
    REG_IME=0;
    SetRompage_MODE(bank,SYSTEM_MODE_OS);
    int differs=0;
    // Read the keypad directly while mapped. All exits restore the kernel
    // bank before enabling IRQs or returning to ROM code.
    for(u32 i=0;i<MAX_pReadCache_size/2;) {
        if(!(REG_KEYINPUT&KEY_B)){differs=-1;goto restore;}
        for(u32 end=i+2048;i<end;i++)cache[i]=rom[i];
    }
    SetRompage_MODE(gl_currentpage,SYSTEM_MODE_OS);
    REG_IME=ime;

    REG_IME=0;
    SetRompage_MODE(bank,SYSTEM_MODE_OS);
    for(u32 i=0;i<MAX_pReadCache_size/2;) {
        if(!(REG_KEYINPUT&KEY_B)){differs=-1;goto restore;}
        for(u32 end=i+2048;i<end;i++) {
            u16 a=cache[i],b=rom[i];
            if(a==b || differs)continue;
            differs=1;
            if(!r->different) {
                unsigned high=(u8)a==(u8)b;
                r->firstAddress=address+2*i+high;
                r->firstValue=a>>(8*high);
                r->secondValue=b>>(8*high);
            }
        }
    }
restore:
    SetRompage_MODE(gl_currentpage,SYSTEM_MODE_OS);
    REG_IME=ime;
    return differs;
}

NorReadStatus CheckNorReads(u32 index,NorReadReport *r,int (*cancel)(const NorReadReport *),
                            const u32 *expected,u8 *map)
{
    *r=(NorReadReport){0};
    // The browser has already validated the directory and allocation map.
    // Check page numbers before shifting so a corrupt u16 cannot wrap.
    if(nor_error || game_total_NOR>MAX_NOR || index>=game_total_NOR)return READ_INVALID;
    u32 page=pNorFS[index].rompage,size=pNorFS[index].filesize;
    if(page<(First_game_address>>17) || page>=(NOR_end_address>>17) ||
       (page&1) || !size || (size&0x3ffff) ||
       size>NOR_end_address-(page<<17))return READ_INVALID;
    r->total=size>>17;
    for(;r->checked<r->total;r->checked++) {
        if(cancel(r))return READ_CANCELLED;
        u32 address=(page+r->checked)<<17;
        unsigned flags=PAGE_READ|(expected?PAGE_VERIFIED:0);
        // Publish only complete pages. Keep both attempts in the map, but
        // count a page at most once per failure type in the game summary.
        NorReadReport next=*r;
        for(unsigned retry=0;retry<2;retry++) {
            int differs=checkNorPage(address,&next);
            if(differs<0)return READ_CANCELLED;
            if(differs) {
                flags|=retry?RETRY_DIFFERENT:PAGE_DIFFERENT;
                next.different=r->different+1;
            }
            if(expected) {
                u32 got;
                if(!scanPageCRC(&got))return READ_CANCELLED;
                if(got!=expected[r->checked]) {
                    flags|=retry?RETRY_MISMATCH:PAGE_MISMATCH;
                    if(!next.mismatched) {
                        next.firstMismatch=address;
                        next.expected=expected[r->checked];
                        next.observed=got;
                    }
                    next.mismatched=r->mismatched+1;
                }
            }
            if(!(flags&(PAGE_DIFFERENT|PAGE_MISMATCH)))break;
        }
        if(flags&PAGE_REPEAT)next.repeated++;
        *r=next;
        if(map)map[page+r->checked-(First_game_address>>17)]=flags;
    }
    return READ_COMPLETE;
}

// Only RAM-resident functions may execute while the game bank is mapped.
int IWRAM_CODE bzCompareBlock(u32 address,const u8 *buffer)
{
    u16 ime=REG_IME;
    REG_IME=0;
    SetRompage_MODE(gl_currentpage+((address>>23)<<12),SYSTEM_MODE_OS);
    const volatile u16 *rom=(const volatile u16 *)(FlashBase_S98+(address&0x7fffff));
    const u16 *expected=(const u16 *)buffer;
    u32 i=0;
    for(;i<0x10000;i++) {
        u16 actual=rom[i];
        if(actual!=expected[i]) {
            norFailure=(NorFailure){NOR_VERIFY,NOR_MISMATCH,address+2*i,expected[i],actual};
            break;
        }
    }
    SetRompage_MODE(gl_currentpage,SYSTEM_MODE_OS);
    REG_IME=ime;
    return i==0x10000;
}
