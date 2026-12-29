/* Modified by Breeze contributors from EZ-FLASH Air 1.06 (ceab997). */
#include <gba_video.h>
#include <gba_interrupt.h>
#include <gba_systemcalls.h>
#include <gba_input.h>
#include <stdio.h>
#include <stdlib.h>
#include <gba_base.h>
#include <gba_dma.h>
#include <string.h>
#include <stdarg.h>
#include <gba_timers.h>

#include "ez_define.h"
#include "ff.h"
#include "draw.h"
#include "ezkernel.h"
#include "Ezcard_OP.h"
#include "saveMODE.h"
#include "RTC.h"
#include "NORflash_OP.h"
#include "lang.h"
#include "breeze.h"
#include "GBApatch.h"
#include "showcht.h"
#include "helpwindow.h"


FM_FILE_FS pFilename_buffer[MAX_files]EWRAM_BSS;
FM_NOR_FS pNorFS[MAX_NOR]EWRAM_BSS;
FM_Folder_FS pFolder[MAX_folder]EWRAM_BSS;

FM_FILE_FS pFilename_temp;

u32 FAT_table_buffer[FAT_table_size/4]EWRAM_BSS;
u8 pReadCache [MAX_pReadCache_size]EWRAM_BSS __attribute__((aligned(4)));

u8 NOR_FAT_buffer[NOR_FAT_SIZE] EWRAM_BSS __attribute__((aligned(2)));

TCHAR currentpath[MAX_path_len];
u32 game_total_SD;
u32 game_total_NOR;
u32 folder_total;

u32 gl_currentpage;
u32 gl_norOffset;
u16 gl_engine_sel;


u16 gl_show_Thumbnail;
u16 gl_ingame_RTC_open_status;


u8 __attribute__((aligned(4)))GAMECODE[4];

FATFS EZcardFs;
FILINFO fileinfo;
DIR dir;
FIL gfile;

u16 gl_reset_on;
//u16 gl_rts_on;
//u16 gl_sleep_on;
u16 gl_cheat_on;


u16 gl_auto_save_sel;
u16 gl_ModeB_init;



u8 __attribute__((aligned(4)))Tempbuff[16];
//----------------------------------------

u16 SAV_info_buffer [0x200]EWRAM_BSS;

//******************************************************************************
void delay(u32 R0)
{
  int volatile i;

  for ( i = R0; i; --i );
  return;
}
//---------------------------------------------------------------------------------
void wait_btn()
{
	while(1)
	{
		VBlankIntrWait();
		scanKeys();
		u16 keys = keysUp();
		if (keys & KEY_B) {
			break;
		}
	}
	//while(*(vu16*)0x04000130 == 0x3FF );
	//while(*(vu16*)0x04000130 != 0x3FF );
}
//---------------------------------------------------------------------------------

//---------------------------------------------------------------------------------
u32 Get_file_size_NOR(u32 show_offset,u32 line,char*str)
{
		u32 filesize;

		filesize = pNorFS[show_offset+line].filesize >>20 ;//M
		sprintf(str,"%4luM",filesize);
		if(filesize ==0)
		{
			filesize = pNorFS[show_offset+line].filesize /1024 ;//K
			sprintf(str,"%4luK",filesize);
		}
		if(filesize ==0)
		{
			filesize = pNorFS[show_offset+line].filesize  ;
			sprintf(str,"%4luB",filesize);
		}
		return filesize;
}
//---------------------------------------------------------------------------------
void Show_ICON_filename_NOR(u32 show_offset,u32 file_select)
{
	int need_show;
	int line;
	char msg[20];
	u16 name_color = gl_color_text;	
	u32 y_offset= 20;	
	u32 char_num=32;
	u32 filesize;
	
	
	if(game_total_NOR<10)
		need_show = game_total_NOR;
	else
		need_show = 10;

	for(line=0;line<need_show;line++)
	{
		if(line== file_select){
			Clear(17,20 + file_select*14,240-17,13,gl_color_selectBG_nor,1);
		}		

		DrawPic((u16*)gImage_icon_nor/*(gImage_icons+2*16*14*2)*/,
			0,
			y_offset + line*14,
			16,
			14,
			1,
			gl_color_text,
			1);

		DrawHZText12(pNorFS[show_offset+line].filename, char_num, 1+16, y_offset + line*14, name_color,1);
		
				
		filesize = Get_file_size_NOR(show_offset, line,msg);		
		DrawHZText12(msg,0,208,y_offset + line*14, name_color,1);

	}
}
//---------------------------------------------------------------------------------
void Show_free_space(void)
{
	char msg[20];
	sprintf(msg,"[%s%dM]",gl_free,(0x8000000-gl_norOffset)/0x100000);
	DrawHZText12(msg,0,175,3, gl_color_text,1);	
}
//---------------------------------------------------------------------------------

void Show_MENU_btn()
{
	char msg[30];
	Clear(60,118-1,55,14,gl_color_MENU_btn,1);
	Clear(125,118-1,55,14,gl_color_MENU_btn,1);
	sprintf(msg,"%s",gl_menu_btn);
	DrawHZText12(msg,0,60,118, gl_color_text,1);
}
//---------------------------------------------------------------------------------
void Show_MENU(u32 menu_select,PAGE_NUM page,u32 havecht,u32 Save_num,u32 is_menu,u32 firstgame)
{
	int line;
	u32 y_offset= 30;
	u16 name_color;
	char msg[30];
	u8 MAXline=3;
	
	u32 linemax;// = (page==NOR_list)?3:(5+havecht);
	if(page==NOR_list){
		if(firstgame){
			linemax = 5;//load and save sav file
		}
		else {
			linemax = MAXline;
		}
	}
	else{
		linemax = MAXline + havecht;
	}
		
	
	
	if(is_menu){
		linemax = 1;
	}
		
	for(line=0;line<linemax;line++)
	{		
		if(line== menu_select){
			name_color = gl_color_selected;
		}
		else if(line == 1){
			name_color = gl_color_text;	

		}
		else if(line == MAXline){
			if(havecht==1 && gl_cheat_on==0)
			{
				name_color = gl_color_MENU_btn;
			}
			else if(gl_cheat_count)
			{
				name_color = gl_color_cheat_count;
			}
			else{
				name_color = gl_color_text;
			}			
		}				
		else{
			name_color = gl_color_text;
		}

		if(page==NOR_list)
			DrawHZText12(gl_nor_op[line], 32, 60, y_offset + line*14, name_color,1);
		else
		{
			if(line == MAXline)//cheat
			{
				sprintf(msg,"%s(%ld)",gl_rom_menu[line],gl_cheat_count);
				DrawHZText12(msg, 32, 60, y_offset + line*14, name_color,1);
			}
			else{
				DrawHZText12(gl_rom_menu[line], 32, 60, y_offset + line*14, name_color,1);
							
				if(line == (MAXline-1))//save tpye
				{				
					switch(Save_num)
					{
						case 1:sprintf(msg,"%s","<  SRAM  >");//0x11
							break;
						case 2:sprintf(msg,"%s","<EEPROM8K>");//0x22
							break;
						case 3:sprintf(msg,"%s","<EEPROM512>");//0x23
							break;				
						case 4:sprintf(msg,"%s","<FLASH64 >");//0x32
							break;
						case 5:sprintf(msg,"%s","<FLASH128>");//0x31
							break;	
						case 0:	
						default:	
							sprintf(msg,"%s",     "<  AUTO  >");	
							break;			
						
					}
					//ClearWithBG((u16*)gImage_MENU -64,60+60, y_offset + line*14, 10*6, 13, 1);
					DrawHZText12(msg, 32, 60+54, y_offset + line*14, name_color,1);					
				}
			}
		}
	}
}
//------------------------------------------------------------------

void init_FAT_table(void)
{
	//memset(FAT_table_buffer,0,0x200);
	FAT_table_buffer[0] = 0x00000000;
	CpuFastSet( FAT_table_buffer, FAT_table_buffer, FILL | (FAT_table_size/4));
	FAT_table_buffer[2] = 0xFFFFFFFF;
}
//---------------------------------------------------------------------------------

u8 Check_saveMODE(u8 gamecode[])
{
	u32 i;
	BYTE savemode = 0x10;
	dmaCopy((void*)saveMODE_table, (void*)pReadCache, sizeof(saveMODE_table));
	for(i=0;i<3000;i++)
	{
		if( memcmp( ((SAVE_MODE_*)pReadCache)[i].gamecode,"FFFF",4) ==0)
		{			
			break;
		}	
		else if(  memcmp( ((SAVE_MODE_*)pReadCache)[i].gamecode,gamecode,4) ==0 )
		{
			savemode = ((SAVE_MODE_*)pReadCache)[i].savemode;
			break;
		}
	}
	return savemode;
}
//---------------------------------------------------------------
u8 Get_saveMODE(u8 Save_num,u32 gamefilesize)
{
	u8 saveMODE;
	if(Save_num==0)//auto
	{
		saveMODE = Check_saveMODE(GAMECODE);
	}
	else //Manual selection
	{
		switch(Save_num)
		{
			case 0x1:saveMODE=0x11;break;//SRAM
			case 0x2:
				if(gamefilesize> 0x1200000){//some eeprom modify rom 
					saveMODE=0x23;//32M //EEPROM8K
				}
				else{ 
					saveMODE=0x22;//EEPROM8K
				}
				break;
			case 0x3:saveMODE=0x21;break;//EEPROM512
			case 0x4:saveMODE=0x32;break;//FLASH64
			case 0x5:saveMODE=0x31;break;//FLASH128
			case 0xf:saveMODE=0x10;break;	
			default:saveMODE=0x00;break;					
		}
	}
	return saveMODE;
}
//---------------------------------------------------------------------------------
void CheckSwitch(void)
{
	gl_reset_on = Read_SET_info(address_v_reset);

	gl_cheat_on = Read_SET_info(address_v_cheat);
	if( (gl_reset_on != 0x0) && (gl_reset_on != 0x1))
	{
		gl_reset_on = 0x0;
	}

	if( (gl_cheat_on != 0x0) && (gl_cheat_on != 0x1))
	{
		gl_cheat_on = 0x0;
	}		
	
	gl_show_Thumbnail = Read_SET_info(address_show_Thumbnail);
	if( (gl_show_Thumbnail != 0x0) && (gl_show_Thumbnail != 0x1))
	{
		gl_show_Thumbnail = 0x0;
	}
	
	
	gl_auto_save_sel = Read_SET_info(address_auto_save_sel);
	if( (gl_auto_save_sel != 0x0) && (gl_auto_save_sel != 0x1))
	{
		gl_auto_save_sel = 0x0;
	}	
	
	gl_ModeB_init = Read_SET_info(address_ModeB_INIT);
	if( (gl_ModeB_init != 0x0) && (gl_ModeB_init != 0x1) )
	{
		gl_ModeB_init = 0x1;
	}
}
//---------------------------------------------------------------------------------

// Breeze reads external emulators only during NOR installation.
#ifdef BREEZE_LYNX
enum { EMU_GG=4, EMU_SMS=5, EMU_LYNX=6, EMU_LAST=EMU_LYNX };
#elif defined(BREEZE_S8)
enum { EMU_GG=4, EMU_SMS=5, EMU_LAST=EMU_SMS };
#else
enum { EMU_LAST=3 };
#endif
static const char *emuPath(u32 type) {
#ifdef BREEZE_LYNX
    if (type==EMU_LYNX) return "/BREEZE/EMU/lodjurgba.gba";
#endif
#ifdef BREEZE_S8
    if (type==EMU_GG) return "/BREEZE/EMU/gggba.gba";
    if (type==EMU_SMS) return "/BREEZE/EMU/smsgba.gba";
#endif
    return type == 3 ? "/BREEZE/EMU/pocketnes.gba" : "/BREEZE/EMU/jagoombacolor.gba";
}

static int readExact(FIL *file, u8 *dst, u32 count) {
    UINT got;
    return f_read(file,dst,count,&got)==FR_OK && got==count;
}

#ifdef BREEZE_LYNX
#define LYNX_BIOS "/BREEZE/EMU/lynxboot.img"
enum { LYNX_PREFIX=64+512+64 };

static void lynxRecord(u8 *dst,u32 size,int bios,const char *name) {
    memset(dst,0,64);
    memcpy(dst,"ALX\x1a",4);
    memcpy(dst+4,&size,4);
    dst[16]=bios;
    for (unsigned i=0;i<31 && name[i];i++) {
        u8 ch=name[i];
        dst[32+i]=(ch>=32 && ch<=126) ? ch : '_';
    }
}

// Validate both inputs before reserving NOR. Rewind to retain the LNX header.
static u32 prepareLynx(FIL *game,const char *name,u8 *h,u32 size) {
    if (size<64) return 10;
    if (!readExact(game,h,64) || f_lseek(game,0)!=FR_OK) return 1;
    u32 page=h[4]+256*h[5];
    if (memcmp(h,"LYNX",4) || h[6] || h[7] || h[8]!=1 || h[9] ||
        h[58]>2 || h[59] || size!=64+256*page ||
        (page!=256 && page!=512 && page!=1024 && page!=2048)) return 10;
    FIL boot;
    FRESULT opened=f_open(&boot,LYNX_BIOS,FA_READ);
    if (opened!=FR_OK) return opened==FR_NO_FILE || opened==FR_NO_PATH ? 11 : 1;
    int ok=f_size(&boot)==512 && readExact(&boot,h+64,512);
    f_close(&boot);
#ifdef LYNX_TEST_BIOS
    const u32 expected=0x1c613576; // FAT16 fixture only
#else
    const u32 expected=0x0d973c9d;
#endif
    if (!ok || crc32(h+64,512)!=expected) return 12;
    lynxRecord(h,512,1,"lynxboot.img");
    lynxRecord(h+576,size,0,name);
    return 0;
}
#endif

static const char *emuCode(u32 type) {
#ifdef BREEZE_LYNX
    if (type==EMU_LYNX) return "LODE";
#endif
#ifdef BREEZE_S8
    if (type==EMU_GG) return "GGGE";
    if (type==EMU_SMS) return "SMSE";
#endif
    return type==3 ? "PNES" : "GMBC";
}

// Structural checks only. A plausible cartridge header cannot establish
// that the executable is safe or implements the required append format.
static int validEmuHeader(u8 *h,u32 size,const char *code) {
    // ARM B at offset zero, PC = 8. Negative offsets cannot reach the body.
    u32 entry=8+4*(h[0] | (h[1]<<8) | (h[2]<<16));
    if (h[3]!=0xea || entry<0xc0 || entry>=size || h[0xb2]!=0x96 ||
        memcmp(h+0xac,code,4) || crc32(h+4,156)!=0xd0beb55e) return 0;
    unsigned sum=0x19;
    for (unsigned i=0xa0;i<=0xbd;i++) sum+=h[i];
    return !(sum&255);
}

static int readEmulator(FIL *file,u32 type,const char *code,u32 *tailCRC) {
    const u32 block=MAX_pReadCache_size;
    FSIZE_t size=f_size(file);
    if (size<0xc4 || size>2*block || (size&3)) return 0;
    // Preflight the entire file before NOR allocation. Check a second block
    // against this read on reuse, without requiring a preapproved build.
    if (size>block) {
        if (f_lseek(file,block)!=FR_OK || !readExact(file,pReadCache,size-block)) return 0;
        *tailCRC=crc32(pReadCache,size-block);
        if (f_lseek(file,0)!=FR_OK) return 0;
    }
    if (!readExact(file,pReadCache,size>block ? block : size) ||
        !validEmuHeader(pReadCache,size,code)) return 0;

    // Only the two known PocketNES builds need the in-memory Air RTC patch.
    u32 rtc;
    if (type!=3) return 1;
    if (size==85048 && crc32(pReadCache,size)==0xd2070c1f) rtc=0x1ea0;
    else if (size==143220 && *tailCRC==0xf826bdf4 &&
             crc32(pReadCache,block)==0x06ac0e1f) rtc=0xcf3c;
    else return 1;
    pReadCache[rtc]=0xc0;
    pReadCache[rtc+1]=0x46;
    return 1;
}

static int IWRAM_CODE programEmuBlock(u32 address) {
    if(!Block_Erase(address) || !WriteFlash_with64word(address,pReadCache,MAX_pReadCache_size)) return 0;
    return !bzVerify() || bzCompareBlock(address,pReadCache);
}

u32 IWRAM_CODE LoadEMU2NOR(TCHAR *filename, u32 NORaddress,u32 is_EMU)
{
    FM_NOR_FS entry = {0};
    FIL core;
    if (is_EMU<1 || is_EMU>EMU_LAST || strlen(filename)>=sizeof entry.filename) return 1;
    char key[104];
    if(!bzSaveName(key,filename)) return 8;
    norFailure.operation=NOR_NONE;
    u16 id=Read_S98NOR_ID();
    if(id!=NOR_ID) {
        norFailure=(NorFailure){NOR_ID_CHECK,NOR_MISMATCH,0,NOR_ID,id};
        return 4;
    }
    const char *code=emuCode(is_EMU);
    FRESULT opened=f_open(&core,emuPath(is_EMU),FA_READ);
#ifdef BREEZE_S8
    // A missing profile may use the legacy core. Never hide a read error,
    // damaged header or switched pair of dedicated executables.
    if ((is_EMU==EMU_GG || is_EMU==EMU_SMS) && opened==FR_NO_FILE) {
        opened=f_open(&core,"/BREEZE/EMU/s8gba.gba",FA_READ);
        code="S8GE";
    }
#endif
    if (opened!=FR_OK) return opened==FR_NO_FILE || opened==FR_NO_PATH ? 6 : 1;
    u32 tailCRC=0;
    if (!readEmulator(&core,is_EMU,code,&tailCRC)) {
        f_close(&core);
        return 7;
    }
    if (f_open(&gfile,filename,FA_READ)!=FR_OK) {
        f_close(&core);
        return 1;
    }
    u32 result=1, reserved=0, address=0;
    if (!f_size(&gfile)) goto done;
    if (f_size(&gfile)>0x2000000) { result=13; goto done; }
    u32 size=f_size(&gfile), prefix=f_size(&core);
    // Keep the append records separate so they can cross block boundaries.
#ifdef BREEZE_LYNX
    u8 header[LYNX_PREFIX];
#else
    u8 header[64];
#endif
    u32 extra=0;
    memcpy(entry.gamename,pReadCache+0xa0,16);
    if (is_EMU==3) {
        extra=48;
        memset(header,0,extra);
        memcpy(header,"SAVE",4);
        memcpy(header+32,&size,4);
        memset(entry.gamename,0,16);
        memcpy(entry.gamename,"PocketNES",9);
#ifdef BREEZE_LYNX
    } else if (is_EMU==EMU_LYNX) {
        u32 error=prepareLynx(&gfile,filename,header,size);
        if (error) { result=error; goto done; }
        extra=LYNX_PREFIX;
#endif
#ifdef BREEZE_S8
    } else if (is_EMU==EMU_GG || is_EMU==EMU_SMS) {
        if (size<8192 || size>0x200000 || (size&3)) { result=9; goto done; }
        extra=64;
        memset(header,0,extra);
        memcpy(header,"SMS\x1a",4);
        memcpy(header+4,&size,4);
        header[8]=(is_EMU==EMU_GG ? 4 : 0);
        for (unsigned i=0;i<31 && filename[i];i++) {
            u8 ch=filename[i];
            header[32+i]=(ch>=32 && ch<=126) ? ch : '_';
        }
#endif
    } else {
        memcpy(entry.gamename,"GOOMBA COLORGMBC",16);
    }
    u32 total=prefix+extra+size;
    if (total>0x2000000) { result=13; goto done; }
    u32 allocation=(total+0x3ffff)&~0x3ffff;
    if (!Check_NOR_flash()) { result=3; goto done; }
    address=Find_NOR_space(allocation);
    if (!address) { result=2; goto done; }
    reserved=allocation/MAX_pReadCache_size;

    const u32 block=MAX_pReadCache_size;
    bzWriteProgress(0,size);
    u32 pos=0, sent=0;
    for (u32 offset=0;offset<allocation;offset+=block) {
        u32 used=prefix>block ? block : prefix;
        if (offset && used && (!readExact(&core,pReadCache,used) ||
                               crc32(pReadCache,used)!=tailCRC)) goto done;
        prefix-=used;
        u32 part=extra-sent;
        if (part>block-used) part=block-used;
        if (part) memcpy(pReadCache+used,header+sent,part);
        sent+=part;
        used+=part;
        u32 want=block-used;
        if (want>size-pos) want=size-pos;
        if (want && !readExact(&gfile,pReadCache+used,want)) goto done;
        used+=want;
        if (used<block) memset(pReadCache+used,0xff,block-used);
        if (used) {
            if (!programEmuBlock(address+offset)) { result=4; goto done; }
        } else if (!Block_Erase(address+offset) ||
                   (bzVerify() && !bzCompareBlock(address+offset,pReadCache))) {
            result=4; goto done;
        }
        pos+=want;
        bzWriteProgress(pos,size);
    }
    entry.rompage=address>>17;
    entry.filesize=allocation;
    entry.savemode=0xee;
    entry.reserved1=is_EMU;
    strcpy(entry.filename,filename);
    pNorFS[game_total_NOR]=entry;
    result=CommitCatalog() ? 0 : 4;
done:
    if (result && reserved)
        memset(NOR_FAT_buffer+((address-First_game_address)>>17),0,reserved);
    f_close(&gfile);
    f_close(&core);
    return result;
}
//---------------------------------------------------------------------------------
extern u16 SET_info_buffer [0x200]EWRAM_BSS;

static int natural(const char *a,const char *b) {
    const char *x=a,*y=b;
    while(*x && *y) {
        if(*x>='0' && *x<='9' && *y>='0' && *y<='9') {
            while(*x=='0')x++;
            while(*y=='0')y++;
            int n=strspn(x,"0123456789"),m=strspn(y,"0123456789");
            if(n!=m)return n-m;
            int cmp=memcmp(x,y,n);
            if(cmp)return cmp;
            x+=n;y+=m;
        } else {
            int cmp=strncasecmp(x,y,1);
            if(cmp)return cmp;
            x++;y++;
        }
    }
    return *x || *y ? (u8)*x-(u8)*y : strcmp(a,b);
}

// Shell sort avoids a full quadratic pass over large directories.
static void sort_entries(void *table,unsigned total,unsigned size) {
    char *base=table;
    for(unsigned gap=total/2;gap;gap/=2) {
        for(unsigned i=gap;i<total;i++) {
            unsigned j=i;
            memcpy(&pFilename_temp,base+i*size,size);
            while(j>=gap && natural(base+(j-gap)*size,pFilename_temp.filename)>0){
                memcpy(base+j*size,base+(j-gap)*size,size);
                j-=gap;
            }
            memcpy(base+j*size,&pFilename_temp,size);
        }
    }
}
void Sort_folder(u32 n){sort_entries(pFolder,n,sizeof *pFolder);}
void Sort_file(u32 n){sort_entries(pFilename_buffer,n,sizeof *pFilename_buffer);}

// Read just the ROM header. Browsing must not alter the installer's game ID.
static int readGameHeader(const TCHAR *name, u8 *code, u32 *size) {
    if(f_open(&gfile,name,FA_READ)!=FR_OK)return 0;
    UINT n;
    int ok=f_size(&gfile)<=0xffffffffUL && f_lseek(&gfile,0xac)==FR_OK &&
           f_read(&gfile,code,4,&n)==FR_OK && n==4;
    if(size)*size=f_size(&gfile);
    return f_close(&gfile)==FR_OK && ok;
}

// BMP fields start at unaligned offsets on ARM7.
static u32 bmp32(const u8 *p) {
    return p[0] | (u32)p[1]<<8 | (u32)p[2]<<16 | (u32)p[3]<<24;
}

u32 Load_Thumbnail(TCHAR *name) {
    u8 id[5]={0};
    if(!readGameHeader(name,id,NULL))return 0;
    for(int i=0;i<4;i++) {
        if(!((id[i]>='A' && id[i]<='Z') || (id[i]>='a' && id[i]<='z') ||
             (id[i]>='0' && id[i]<='9') || id[i]=='.'))return 0;
    }
    // A dot is the current directory in the stock layout (e.g. IMGS/1/1.42.bmp).
    char path[32]="/IMGS/";
    int pos=6;
    for(int i=0;i<2;i++)if(id[i]!='.') {
        path[pos++]=id[i];
        path[pos++]='/';
    }
    sprintf(path+pos,"%s.bmp",(char*)id);
    if(f_open(&gfile,path,FA_READ)!=FR_OK)return 0;
    enum { HEADER=54, ROW=120*2, HEIGHT=80, BYTES=HEADER+ROW*HEIGHT };
    u8 *p=pReadCache+0x10000;
    UINT n;
    int ok=f_read(&gfile,p,BYTES,&n)==FR_OK && n==BYTES;
    if(f_close(&gfile)!=FR_OK || !ok)return 0;
    // The Air pack stores top-down (-80) scanlines with red in the low bits.
    // Ignore trailing padding, but require a complete, uncompressed 16-bit image.
    s32 height=(s32)bmp32(p+22);
    if(p[0]!='B' || p[1]!='M' || bmp32(p+10)!=HEADER || bmp32(p+14)!=40 ||
       bmp32(p+18)!=120 || (height!=-HEIGHT && height!=HEIGHT) ||
       bmp32(p+26)!=(1 | (16<<16)) || bmp32(p+30)!=0)return 0;
    if(height>0) {
        for(int y=0;y<HEIGHT/2;y++) {
            u8 *top=p+HEADER+ROW*y, *bottom=p+HEADER+ROW*(HEIGHT-1-y);
            for(int i=0;i<ROW;i++) {
                u8 tmp=top[i];top[i]=bottom[i];bottom[i]=tmp;
            }
        }
    }
    return 1;
}

void SD_list_L_START(u32 off,u32 pos,u32 dirs) {
    char *s=pFilename_buffer[off+pos-dirs].filename;
    char path[MAX_path_len+101];
    snprintf(path,sizeof path,"%s%s%s",currentpath,strcmp(currentpath,"/")?"/":"",s);
    if(bzConfirmFile("Delete SD file?",NULL,path) && f_unlink(path)!=FR_OK)
        bzNotice("Delete failed","Check the microSD");
}
u32 Check_file_type(TCHAR *s) {
    const char *ext=strrchr(s,'.');
    if(ext && ext!=s){
        if(!strcasecmp(ext,".gba"))return 0;
        if(!strcasecmp(ext,".gbc"))return 1;
        if(!strcasecmp(ext,".gb"))return 2;
        if(!strcasecmp(ext,".nes"))return 3;
#ifdef BREEZE_LYNX
        if(!strcasecmp(ext,".lnx"))return EMU_LYNX;
#endif
#ifdef BREEZE_S8
        if(!strcasecmp(ext,".gg"))return EMU_GG;
        if(!strcasecmp(ext,".sms"))return EMU_SMS;
#endif
    }
    return 255;
}

void Show_error_num(u8 error_num)
{
	char msg[50];

	switch(error_num)
	{
		case 0x0:
			sprintf(msg,"%s",gl_error_0);
			break;
		case 0x1:
			sprintf(msg,"%s",gl_error_1);
			break;
		case 0x2:
			sprintf(msg,"%s",gl_error_2);
			break;
		case 0x3:
			sprintf(msg,"%s",gl_error_3);
			break;
		case 0x4:
			sprintf(msg,"%s",gl_error_4);
			break;
		case 0x5:
			sprintf(msg,"%s",gl_error_5);
			break;
		case 0x6:
			sprintf(msg,"Save error");
			break;
		default:
			sprintf(msg,"Card error");
			break;				
	}

	bzNotice(msg,"Check the microSD card");
}
//---------------------------------------------------------------------------------
u32 Get_savefilesize(BYTE saveMODE)
{
	u32 savefilesize;
	switch(saveMODE)
	{
		case 0x00:savefilesize=0x0;break;//no save
		case 0x11:savefilesize=0x8000;break;//SRAM_TYPE 32k
		case 0x21:savefilesize=0x200;break;//EEPROM_TYPE 512
		case 0x22:savefilesize=0x2000;break;//EEPROM_TYPE 8k	
		case 0x23:savefilesize=0x2000;break;//EEPROM_TYPE v125 v126 must use 8k
		case 0x32:savefilesize=0x10000;break;//FLASH_TYPE 64k
		case 0x33:savefilesize=0x10000;break;//FLASH512_TYPE 64k	
		case 0x31:savefilesize=0x20000;break;//FLASH1M_TYPE 128k
		case 0xee:savefilesize=0x10000;break;//EMU 64k	
		default:	savefilesize=0x10000;break;//UNKNOW,FF  for homebrew SRAM_TYPE	//2018-4-23 some emu homebrew need 64kByte	
	}
	return 	savefilesize;
}
//---------------------------------------------------------------------------------
u8 Process_savefile(u32 is_EMU,TCHAR *pfilename,u32 gamefilesize,BYTE saveMODE)
{
	u32 res;
    u32 savefilesize=Get_savefilesize(is_EMU ? 0xee : saveMODE);
    TCHAR savfilename[104];
    if(is_EMU && strlen(pfilename)>96) {
        bzNotice("Name too long for new save","Shorten name and reinstall");
        return 7;
    }
    if(savefilesize) {
        if(f_chdir(SAVER_FOLDER)!=FR_OK || !bzSaveName(savfilename,pfilename)) return 2;
        if(!bzPrepareSave(savfilename,pfilename)) return 7;
        res=f_open(&gfile,savfilename,FA_READ);
        if(res==FR_OK) {
            u32 actual=f_size(&gfile);
            if(f_close(&gfile)!=FR_OK) return 4;
            if(actual!=savefilesize) {
                char detail[42];
                sprintf(detail,"%lu bytes, need %lu",actual,savefilesize);
                bzNotice("Save size mismatch",detail);
                return 7;
            }
        } else if(res==FR_NO_FILE) {
            ShowbootProgress(gl_make_sav);
            if(!bzCreate(savfilename,savefilesize)) return 5;
        } else return 4;
        if(!bzLoad(savfilename,savefilesize))return 4;
        memset(SAV_info_buffer,0,sizeof SAV_info_buffer);
        SAV_info_buffer[0]=0x11;
        SAV_info_buffer[1]=savefilesize>>9;
        strcpy((char*)&SAV_info_buffer[2],savfilename);
        if(!Save_sav_info(SAV_info_buffer,0x200)) {
            bzNotice("Save marker write failed","Launch stopped. Check cartridge.");
            return 7;
        }
    }

	if(is_EMU) saveMODE = 0x10;
	
	
	
	FAT_table_buffer[0x1F0/4] = gamefilesize;//size
	FAT_table_buffer[0x1F4/4] = DMA_COPY_MODE;  //rom copy to psram
	FAT_table_buffer[0x1F8/4] = (&EZcardFs)->csize;//0x40;  //secort of cluster
	FAT_table_buffer[0x1FC/4] = ((u32)saveMODE<<24) | savefilesize;  //save mode and save file size
	//DEBUG_printf(" %08X %08X ", FAT_table_buffer[0],FAT_table_buffer[1]);
	//DEBUG_printf(" %08X %08X ", FAT_table_buffer[2],FAT_table_buffer[3]);
	//DEBUG_printf(" %08X %08X ", FAT_table_buffer[4],FAT_table_buffer[5]);
	//DEBUG_printf(" %08X %08X ", FAT_table_buffer[0x200/4],FAT_table_buffer[0x204/4]);		
	//DEBUG_printf(" %08X %08X ", FAT_table_buffer[0x208/4],FAT_table_buffer[0x20C/4]);
	//DEBUG_printf(" %08X %08X ", FAT_table_buffer[0x1F0/4],FAT_table_buffer[0x1F4/4]);
	//DEBUG_printf(" %08X %08X ", FAT_table_buffer[0x1F8/4],FAT_table_buffer[0x1FC/4]);					
	//wait_btn();
	return 0;
}
//---------------------------------------------------------------------------------

//---------------------------------------------------------------------------------
//---------------------------------------------------------------------------------
//---------------------------------------------------------------------------------
//---------------------------------------------------------------------------------
// Program entry point
//---------------------------------------------------------------------------------

int main(void) {
    irqInit();
    irqEnable(IRQ_VBLANK);
    REG_IME=1;
    gl_currentpage=0;
    SetMode(MODE_3|BG2_ENABLE);
    SD_Disable();
    Set_RTC_status(1);
    LoadEnglish();
    bzSplash();
    CheckSwitch();
    if(f_mount(&EZcardFs,"",1)!=FR_OK) {
        bzStatus("SD card error. Power off.");
        for(;;)VBlankIntrWait();
    }
    bzPending();
    bzBrowser(0);
    return 0;
}

void Boot_NOR_game(u32 show_offset,	u32 file_select,u32 key_L)
{
	//TCHAR savfilename[100];	
	TCHAR *pfilename;
	u32 gamefilesize=0;
	BYTE SAVEMODE; 
	BYTE error_num;
	u32 res;
	u8 is_EMU;
	
	Clear(0, 0, 240, 160, gl_color_cheat_black, 1);
	DrawHZText12(gl_Loading,0,(240-strlen(gl_Loading)*6)/2,74, gl_color_text,1);

	init_FAT_table();		
	
	res = f_mkdir(SAVER_FOLDER);//"/SAVER"
	if((res != FR_OK) && (res != FR_EXIST)){
		error_num = 2;
		Show_error_num(error_num);
		return;
	}
		
	//boot nor game 
	pfilename = pNorFS[show_offset+file_select].filename;
	gamefilesize = pNorFS[show_offset+file_select].filesize;
	SAVEMODE = pNorFS[show_offset+file_select].savemode;	
	is_EMU = pNorFS[show_offset+file_select].reserved1;
	
	ShowbootProgress(gl_check_sav);				
	//memcpy(savfilename,pfilename,100);
	error_num = Process_savefile(is_EMU,pfilename,gamefilesize,SAVEMODE);
    if(error_num==7) return; // Save dialog already handled.
	if(error_num != 0){
		Show_error_num(error_num);
		return;
	}
	
	FAT_table_buffer[0x1F4/4] = SET_PARAMETER_MODE;
	bzRecent(pfilename);
	Send_FATbuffer(FAT_table_buffer,1); //only RTS FAT and some parameter
	//DEBUG_printf("rompage=%x ,L %x",pNorFS[show_offset+file_select].rompage,key_L);
	//wait_btn();
	SetRompageWithHardReset(pNorFS[show_offset+file_select].rompage,key_L);
	while(1);	
}
//---------------------------------------------------------------

// Mode B boots from the first physical page, even when the catalog has gaps.
int bzOwnsFram(u32 index) {
    return index<game_total_NOR && pNorFS[index].rompage==(First_game_address>>17);
}
static u8 FRAM_save_op(u32 index,u8 op) {
    if(!bzOwnsFram(index))return 3;
    char name[104];
    if(!bzSaveName(name,pNorFS[index].filename))return 3;
    if(!bzConfirm(op==OP_LOAD?"Load save into FRAM?":"Back up FRAM to SD?",name))return 0;
    u32 n=Get_savefilesize(pNorFS[index].reserved1 ? 0xee : pNorFS[index].savemode);
    if(!n) { bzNotice("No save for this game",name); return 0; }
    if(!bzPrepareSave(name,pNorFS[index].filename)) return 0;
    if(op!=OP_LOAD) Bank_Switching(0);
    int ok=op==OP_LOAD?bzLoad(name,n):bzBackup(name,n);
    bzNotice(ok?(op==OP_LOAD?"Save loaded":"Save backed up"):"Save operation failed",name);
    return 0;
}

u8 NOR_list_MENU(u32 show_offset,	u32 file_select)
{
	//u32 res;
	u32 MENU_max;
	u32 MENU_line=0;
	u32 re_menu=1;
	u16 keysdown;
	u16 keysup;

	//TCHAR *pfilename;

	u8 error_num;

			
	//pfilename = pNorFS[show_offset+file_select].filename;
	int fram=bzOwnsFram(show_offset+file_select);
	MENU_max=fram?4:2;
	DrawPic((u16*)gImage_MENU, 56, 25, 128, 110, 0, 0, 1);//show menu pic		
	Show_MENU_btn();			
	while(1)//3
	{
		if(re_menu)
		{				
			Show_MENU(MENU_line,NOR_list, 0,0,0,fram);
		}
		VBlankIntrWait();
		
    re_menu=0;
		scanKeys();
		keysdown  = keysDown();
		keysup  = keysUp();
		//keys_released = keysUp();

		if (keysdown & KEY_DOWN) {
			if (MENU_line < MENU_max) {
       	MENU_line++;
        re_menu=1;
			}
			else if(MENU_line == MENU_max){
        MENU_line=0;
        re_menu=1;	
			}
		}
		else if(keysdown & KEY_UP)
		{
			if (MENU_line ) {
				MENU_line--;
				re_menu=1;
			}
			else if(MENU_line == 0){
				MENU_line=MENU_max;
				re_menu=1;
			}
		}
		else if(keysup & KEY_B)
		{
			return 0;
		}
		else if(keysdown & KEY_A)
		{
    	if(MENU_line==0){//boot to NOR.page
                Boot_NOR_game(show_offset,file_select,(keysHeld() & KEY_L)!=0);
                return 0;
			}
			else if(MENU_line==1){
				if (!bzConfirm("Remove from NOR?",pNorFS[show_offset+file_select].filename)) return 0;
                u32 index=show_offset+file_select;
                u32 thisgame_page=pNorFS[index].rompage;
                u32 startpage=thisgame_page-(First_game_address>>17);
                memset(NOR_FAT_buffer+startpage,0,pNorFS[index].filesize>>17);
                memmove(pNorFS + index, pNorFS + index + 1,
                        (game_total_NOR - index - 1) * sizeof *pNorFS);
                memset(pNorFS + game_total_NOR - 1, 0, sizeof *pNorFS);
                if(!CommitCatalog()) bzNotice("NOR update failed","Check NOR storage");
                else if(!Block_Erase(thisgame_page << 17)) bzNotice("Removed, erase failed","Check cartridge");
				return 1;	
			}
			else if(MENU_line==2){ //
				//format all
				if (!bzConfirm("Erase ALL games on NOR?","This cannot be undone.")) return 0;
                if (!FormatNor()) return 0;
				return 1;				
			}
			else if(MENU_line==3){ //load save data to FARM
				
				error_num = FRAM_save_op(show_offset+file_select,OP_LOAD);
				if(error_num != 0){
					Show_error_num(error_num);
				}				
				return 0;
			}
			else{//save FRAM data
				error_num = FRAM_save_op(show_offset+file_select,OP_SAVE);
				if(error_num != 0){
					Show_error_num(error_num);
				}				
				return 0;			
			}
		}
		/*else if(keysdown & (KEY_START) ) 
		{
			Screenshot();	
		}*/

	}	//3
	
	return 0;
}
//---------------------------------------------------------------
// Render only after restoring the OS bank and IRQs. Leave the progress
// percentage visible and keep the report on screen until B is released.
static void Show_NOR_error(u32 result)
{
    NorFailure f=norFailure;
    if((result==1 || result==4) && f.operation!=NOR_NONE) {
        char line[40];
        Clear(6,36,228,86,BZ_PANEL,1);
        if(f.operation==NOR_SD_READ) {
            bzText("SD read failed",14,43,BZ_ERR);
            sprintf(line,"File block at 0x%08lX",f.offset);
            bzText(line,14,62,BZ_INK);
            if(f.observed) sprintf(line,"FatFs error %u",f.observed);
            else strcpy(line,"Short read");
            bzText(line,14,80,BZ_INK);
        } else {
            const char *area=f.offset>=First_game_address ? "Game" :
                f.offset>=NOR_FAT_offset ? "Mirror" :
                f.offset>=SET_info_offset ? "Settings" :
                f.offset>=NOR_info_offset ? "Directory" : "Cartridge";
            const char *op=f.operation==NOR_ID_CHECK ? "ID" :
                f.operation==NOR_ERASE ? "erase" :
                f.operation==NOR_VERIFY ? "verify" : "program";
            sprintf(line,"%s %s failed",area,op);
            bzText(line,14,43,BZ_ERR);
            sprintf(line,"NOR 0x%08lX   %s",f.offset,
                f.reason==NOR_TIMEOUT ? "Timeout" :
                f.reason==NOR_LIMIT ? "Timing limit" :
                f.reason==NOR_ABORT ? "Buffer abort" : "Mismatch");
            bzText(line,14,62,BZ_INK);
            sprintf(line,"Expected %04X   Read %04X",f.expected,f.observed);
            bzText(line,14,80,BZ_INK);
        }
        bzText("B  Back",14,101,bzAccent);
        wait_btn();
        return;
    }
    Clear(0,140,240,20,gl_color_cheat_black,1);
    DrawHZText12(result == 3 ? (char*)nor_error : result==4 ? "NOR write/verify failed" : result==5 ? "Use clean install" : "NOR or SD error",0,4,144,gl_color_text,1);
    DrawHZText12("B: Back",0,190,144,gl_color_text,1);
    wait_btn();
}

void Show_NOR_FULL(void)
{
	Clear(0,160-15,200,15,gl_color_cheat_black,1);
	DrawHZText12(gl_NOR_full,0,0,160-15, gl_color_NORFULL,1);//"NOR FULL!"
	wait_btn();
}
//---------------------------------------------------------------
u8 SD_list_MENU(u32 show_offset,	u32 file_select,u32 play_re )
{
	u32 res;
	u8 Save_num=0;//save tpye: auto
	u8 old_Save_num=0;		
	u32 havecht;	
	u32 MENU_line=0;
	u32 re_menu=1;
	u32 MENU_max;			
	u32 is_EMU;
	//u32 continue_MENU = 0;
	u16 keysdown;
	u16 keysup;

	u8 error_num;
	//u32 page_mode;
	//TCHAR savfilename[100];	
	TCHAR *pfilename;
	BYTE SAVEMODE;
	
	gl_cheat_count = 0; // Never carry codes to a different installation.
	//press A, show boot MENU;	
	pfilename=pFilename_buffer[show_offset+file_select-folder_total].filename;
	is_EMU=Check_file_type(pfilename);
    if (bzDuplicate(pfilename)) return 0;
	if(is_EMU == 0xff) //can not boot
	{
		return 0;
	}							
	else if(is_EMU)
	{
		havecht = 0;
		Save_num = 0xF;
		MENU_max = 0;
	}
	else{ //gba file
		res=f_chdir(currentpath);//can open  re list game
		havecht = Check_cheat_file(pfilename);	
		old_Save_num = Check_mde_file(pfilename);
        if(old_Save_num==0xff) {
            bzNotice("Save mode file error","Check /SAVER for a name conflict");
            return 0;
        }
		Save_num	= old_Save_num;
		MENU_max = 2 + ((gl_cheat_on==1)? ((havecht>0)?1:0):0) ;			
	}
		
re_show_menu:
	DrawPic((u16*)gImage_MENU, 56, 25, 128, 110, 0, 0, 1);//show menu pic		
	Show_MENU_btn();			
	while(1)//3
	{
		if(re_menu)
		{				
			Show_MENU(MENU_line,SD_list, ((havecht>0)?1:0),Save_num,is_EMU,(show_offset+file_select==0));								
		}
		VBlankIntrWait();
		
    re_menu=0;
		scanKeys();
		keysdown  = keysDown();
		keysup  = keysUp();

		if (keysdown & KEY_DOWN) {
			if (MENU_line < MENU_max) {
       	MENU_line++;
        re_menu=1;
			}
			else if(MENU_line == MENU_max){
        MENU_line=0;
        re_menu=1;	
			}
		}
		else if(keysdown & KEY_UP)
		{
			if (MENU_line ) {
				MENU_line--;
				re_menu=1;
			}
			else if(MENU_line == 0){
				MENU_line=MENU_max;
				re_menu=1;
			}
		}
		else if(keysup & KEY_B)
		{
			gl_cheat_count = 0;

			f_chdir(currentpath);//return to old folder
			return 0;
		}
		else if(keysdown & KEY_LEFT)
		{
			if(MENU_line==2){//save type
				if(Save_num){
					Save_num--;
					re_menu=1;
					DrawPic((u16*)gImage_MENU, 56, 25, 128, 110, 0, 0, 1);//show menu pic
					Show_MENU_btn();
				}
			}
		}
		else if(keysdown & KEY_RIGHT)
		{
			if(MENU_line==2){//save type
				if(Save_num<5){
					Save_num++;	
					re_menu=1;
					DrawPic((u16*)gImage_MENU, 56, 25, 128, 110, 0, 0, 1);//show menu pic
					Show_MENU_btn();
				}
			}
		}	
		else if(keysdown & KEY_A)
		{
			if(MENU_line==1){//check switch
				if(gl_reset_on!=1 && gl_cheat_on!=1)	{
				 bzNotice("Add-ons disabled","Enable reset or cheats first");
                    return 0;
                }
				else break;
			}
			else if(MENU_line==3){
				//open cht file
				Open_cht_file(pfilename,havecht);	
				re_menu=1;
				MENU_line=1;
				goto re_show_menu;	
			}
			else if(MENU_line==2){//save type
				// do nothing
			}
			else{ //MENU_line==0   load to NOR
				break;
			}
			
		}

	}	//3

	Clear(0, 0, 240, 160, gl_color_cheat_black, 1);
	DrawHZText12(gl_Loading,0,(240-strlen(gl_Loading)*6)/2,74, gl_color_text,1);

	u32 gamefilesize=0;
    norFailure.operation=NOR_NONE;
	init_FAT_table();
	if(f_chdir(currentpath)!=FR_OK ||
	   (!is_EMU && !readGameHeader(pfilename,GAMECODE,&gamefilesize))) {
		Show_NOR_error(1);
		return 0;
	}
	SAVEMODE = Get_saveMODE(Save_num,gamefilesize);			
				
	if(is_EMU) // emu game
	{			
		ShowbootProgress(gl_loading_game);	
		f_chdir(currentpath);//return to game folder
		
	  FAT_table_buffer[0x1F4/4] = SET_PARAMETER_MODE;
		Send_FATbuffer(FAT_table_buffer,1);	
		res=LoadEMU2NOR(pfilename,gl_norOffset,is_EMU);
#ifdef BREEZE_LYNX
                if (res==10) { bzNotice("Unsupported Lynx ROM","Use single-bank LNX v1"); return 0; }
                if (res==11) { bzNotice("Missing Lynx BIOS",LYNX_BIOS); return 0; }
                if (res==12) { bzNotice("Check Lynx BIOS",LYNX_BIOS); return 0; }
#endif
                if (res==8) { bzNotice("Shorten game filename","Maximum 96 bytes with extension"); return 0; }
#ifdef BREEZE_S8
                if (res==9) { bzNotice("Check Sega ROM","Use raw 8 KiB to 2 MiB files"); return 0; }
#endif
                if (res==13) { bzNotice("Image too large","32 MiB including emulator"); return 0; }
                if (res==6 || res==7) {
                    bzNotice(res==6 ? "Emulator missing" : "Check emulator file",emuPath(is_EMU));
                    return 0;
                }
                if (res && res != 2) { Show_NOR_error(res); return 0; }
                if(res==2) { bzSpace(); return 0; }
                return 2;
	}		
	else {	//gba file
		if(old_Save_num != Save_num){
			error_num = Make_mde_file(pfilename,Save_num);
			if(error_num){
				Show_error_num(error_num);
				return 0;
			}
		}
		
		// Installation reads the ROM through FatFs. The launch table is built at boot.
		if(f_chdir(currentpath)!=FR_OK){Show_NOR_error(1);return 0;}
  	switch(MENU_line){
	    case 0://WRITE TO NOR CLEAN    	   	
	    	f_chdir(currentpath);//return to game folder
				res = Loadfile2NOR(pfilename, gl_norOffset,0x0,SAVEMODE);
                if (res && res != 2) { Show_NOR_error(res); return 0; }
				if(res==0)//ok
				{
					return 2;
				}
				else if(res==2)
				{
					bzSpace();
					return 1;
				}
	    	break;
	    case 1://WRITE TO NOR ADDON
	    	gl_reset_on = Read_SET_info(address_v_reset);
				gl_cheat_on = Read_SET_info(address_v_cheat);
														
				f_chdir(currentpath);//return to game folder	
				u32 needpatch = gl_reset_on==1 || gl_cheat_on==1;
				res = Loadfile2NOR(pfilename, gl_norOffset,needpatch,SAVEMODE);
                if (res && res != 2) { Show_NOR_error(res); return 0; }
				if(res==0)
				{
					return 2;
				}	
				else if(res==2)
				{
					bzSpace();
					return 0;
				}		
	    	break;
	    default:
	    	break;
	  }
	}	
	return 0;
}
