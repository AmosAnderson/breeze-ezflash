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


#include "jagoombacolor.h"
#include "pocketnes.h"



FM_FILE_FS pFilename_buffer[MAX_files]EWRAM_BSS;
FM_NOR_FS pNorFS[MAX_NOR]EWRAM_BSS;
FM_Folder_FS pFolder[MAX_folder]EWRAM_BSS;

FM_FILE_FS pFilename_temp;

u32 FAT_table_buffer[FAT_table_size/4]EWRAM_BSS;
u8 pReadCache [MAX_pReadCache_size]EWRAM_BSS;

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
u32 Check_game_RTS_FAT(TCHAR *filename,u32 game_save_rts)
{
	u32 res;
	//u32 ret;
	FIL file;
	u32 *FAT_table_P;
	u32 getcluster;
	u32 getcluster_old;
	u32 cluster_num = 0;
	u32 lastest_cluster;

	res = f_open(&file, filename, FA_READ);

	if(res != FR_OK)
			return 0xffffffff;


	#ifdef DEBUG
		//DEBUG_printf("first clust %x;  sec=%x ",(&file)->obj.sclust,	ClustToSect(&EZcardFs,(&file)->obj.sclust)	);
		//DEBUG_printf("fs->fs_type %x",(&EZcardFs)->fs_type);
	#endif
	if((&EZcardFs)->fs_type == FS_FAT16)
	{
		lastest_cluster = 0xFFF8;
	}
	else{
		lastest_cluster = 0xFFFFFF7;
	}
	getcluster =  (&file)->obj.sclust;

	if(game_save_rts == 1)
	{
		FAT_table_P = FAT_table_buffer;
	}
	else
	{
		FAT_table_P = FAT_table_buffer+ FAT_table_RTS_offset/4;
	}	


	*FAT_table_P = 0x00000000;
	FAT_table_P++;
	*FAT_table_P = (ClustToSect(&EZcardFs,getcluster));
	FAT_table_P++;

	getcluster_old = getcluster;
	do {
		getcluster =  Get_NextCluster(&(&file)->obj,getcluster);
        if(getcluster<2 || cluster_num>=EZcardFs.n_fatent || FAT_table_P>=FAT_table_buffer+0x1f0/4-1){f_close(&file);return 0xffffffff;}
		cluster_num++;
		if(getcluster != (getcluster_old+1)) {
			#ifdef DEBUG
				//DEBUG_printf("getcluster = %x",getcluster);
			#endif
			*FAT_table_P = (cluster_num * (&EZcardFs)->csize);//sector_per_cluster
			FAT_table_P++;
			*FAT_table_P = (ClustToSect(&EZcardFs,getcluster));//getcluster;
			FAT_table_P++;
		}
		getcluster_old = getcluster;
	} while(getcluster < lastest_cluster);
	*--FAT_table_P = 0x0;
	*--FAT_table_P = 0xffffffff;

	f_close(&file);
	return 0;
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

u32 IWRAM_CODE LoadEMU2NOR(TCHAR *filename, u32 NORaddress,u32 is_EMU)
{
	UINT  ret;
	u32 filesize;
	u32 res;
	u32 blocknum;
	char msg[20];
	
	u32 Address;
	vu16 page=0;
	//SetPSRampage(page);
	u32 readsize;
	FM_NOR_FS tmpNorFS = {0};
	char temp[50];
	
	u32 fileneedsize;
	
	u32 rom_start_address=0;
	
	Clear(60,160-15,120,15,gl_color_cheat_black,1);
	DrawHZText12(gl_writing,0,78,160-15,gl_color_text,1);
	
	res = f_open(&gfile, filename, FA_READ);
	if(res == FR_OK)
	{
		filesize = f_size(&gfile);	
		
		if(is_EMU<3) 		
			fileneedsize = jagoombacolor_gba_size;//((((jagoombacolor_gba_size+filesize+0x7FFFF)/0x80000)*0x80000));
		else 	
			fileneedsize = pocketnes_gba_size;//((((pocketnes_gba_size+filesize+0x7FFFF)/0x80000)*0x80000));
	}	
	else 
		return 1;
		
	if (!filesize || filesize > 0x4000000 || strlen(filename) >= sizeof tmpNorFS.filename) {
        f_close(&gfile);
        return 1;
    }
    if (is_EMU == 3) fileneedsize += 0x30;
    fileneedsize = (fileneedsize + filesize + 0x3ffff) & ~0x3ffff;


	if (!Check_NOR_flash()) { f_close(&gfile); return 3; }
	u32 Write2Addr = Find_NOR_space(fileneedsize);
	if (!Write2Addr) { f_close(&gfile); return 2; }
			
	switch(is_EMU)
	{
		case 1://gbc
		case 2://gb	
					for(int readcount = 0;readcount<jagoombacolor_gba_size;readcount+=2)
					{
						u16 read_vel  = *(u16*)(jagoombacolor_gba + readcount); 		
						*(u16*)(pReadCache+readcount) = read_vel;			
					}
			
			rom_start_address = jagoombacolor_gba_size;
			memcpy(tmpNorFS.gamename,"GOOMBA COLORGMBC",0x10);				
			break;
		case 3://nes
			dmaCopy((void*)pocketnes_gba,pReadCache, pocketnes_gba_size);
			rom_start_address = pocketnes_gba_size+0x30;
			memcpy(tmpNorFS.gamename,"PocketNES",0x9);
			*(vu32*)Tempbuff = 0x45564153;
			*((vu32*)Tempbuff+1) = 0x0;
			dmaCopy((void*)Tempbuff,pReadCache + rom_start_address -0x30, 0x8);				
			*(vu32*)Tempbuff = filesize;
			dmaCopy((void*)Tempbuff,pReadCache + rom_start_address -0x10, 0x4);
			
			*(vu32*)Tempbuff = 0x709346c0;//usr rtc
			dmaCopy((void*)Tempbuff,pReadCache + 0x1EA0, 0x4);						
			break;
		default:
			break;	
	}

	{		 		 
		tmpNorFS.rompage = Write2Addr >> 17;
		tmpNorFS.filesize = fileneedsize;
		tmpNorFS.have_patch = 0;
		tmpNorFS.is_64MBrom = 0;
		tmpNorFS.savemode = 0xee;
		tmpNorFS.reserved1 = is_EMU;
		
		sprintf(tmpNorFS.filename,"%s",filename);
		dmaCopy(&tmpNorFS,&pNorFS[game_total_NOR], sizeof(FM_NOR_FS));
			
		readsize = 0x20000 - rom_start_address;
        if (readsize > filesize) readsize = filesize;
        if (f_lseek(&gfile, 0) != FR_OK ||
            f_read(&gfile, pReadCache + rom_start_address, readsize, &ret) != FR_OK || ret != readsize) {
            f_close(&gfile);
            return 1;
        }
        memset(pReadCache + rom_start_address + readsize, 0xff, 0x20000 - rom_start_address - readsize);

        bzWriteProgress(0,filesize);
		Block_Erase(Write2Addr);//≤‚ ‘0
		WriteFlash_with64word(Write2Addr,pReadCache,0x20000);
        if(bzVerify() && !bzCompareBlock(Write2Addr,pReadCache)){f_close(&gfile);return 4;}
        bzWriteProgress(readsize,filesize);

		blocknum = 0x20000;
		for(u32 readaddress=readsize;readaddress<filesize;readaddress+=0x20000)
		{		

			u32 want = filesize - readaddress;
            if (want > 0x20000) want = 0x20000;
            if (f_read(&gfile, pReadCache, want, &ret) != FR_OK || ret != want) {
                f_close(&gfile);
                return 1;
            }
            if (want < 0x20000) memset(pReadCache + want, 0xff, 0x20000 - want);

			Block_Erase(Write2Addr+blocknum);
			WriteFlash_with64word(Write2Addr+blocknum,pReadCache,0x20000);
            if(bzVerify() && !bzCompareBlock(Write2Addr+blocknum,pReadCache)){f_close(&gfile);return 4;}
            bzWriteProgress(readaddress+want,filesize);
			blocknum += 0x20000;
		}
		f_close(&gfile);
		Save_NORgame_info((u16*)pNorFS, sizeof pNorFS);
		Save_NOR_FAT_info();
		return 0;
	}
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
    if(bzConfirm("Delete SD file?",s) && f_unlink(s)!=FR_OK)
        bzNotice("Delete failed","Check the microSD");
}
u32 Check_file_type(TCHAR *s) {
    const char *ext=strrchr(s,'.');
    if(ext && ext!=s){
        if(!strcasecmp(ext,".gba"))return 0;
        if(!strcasecmp(ext,".gbc"))return 1;
        if(!strcasecmp(ext,".gb"))return 2;
        if(!strcasecmp(ext,".nes"))return 3;
    }
    return 255;
}

void Show_error_num(u8 error_num)
{
	char msg[50];

	ClearWithBG((u16*)gImage_SD,90, 2, 90, 13, 1);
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
	u32 savefilesize=0;	

    TCHAR savfilename[104];
    if(f_chdir(SAVER_FOLDER)!=FR_OK || !bzSaveName(savfilename,pfilename) || !bzRecover(savfilename))return 2;
    res=f_open(&gfile,savfilename,FA_READ);
    if(res==FR_OK) {
        int valid=f_size(&gfile)>0 && f_size(&gfile)<=131072 && !(f_size(&gfile)&511);
        savefilesize=f_size(&gfile);
        if(f_close(&gfile)!=FR_OK || !valid)return 4;
    } else if(res==FR_NO_FILE){
        savefilesize=Get_savefilesize(saveMODE);
        ShowbootProgress(gl_make_sav);
        if(!bzCreate(savfilename,savefilesize))return 5;
    } else return 4;
    if(savefilesize) {
        Bank_Switching(0);
        if(!bzLoad(savfilename))return 4;
        memset(SAV_info_buffer,0,sizeof SAV_info_buffer);
        SAV_info_buffer[0]=0x11;
        SAV_info_buffer[1]=savefilesize>>9;
        strcpy((char*)&SAV_info_buffer[2],savfilename);
        Save_sav_info(SAV_info_buffer,0x200);
    }

	if(is_EMU) saveMODE = 0x10;
	
	
	
	FAT_table_buffer[0x1F0/4] = gamefilesize;//size
	FAT_table_buffer[0x1F4/4] = DMA_COPY_MODE;  //rom copy to psram
	FAT_table_buffer[0x1F8/4] = (&EZcardFs)->csize;//0x40;  //secort of cluster
	FAT_table_buffer[0x1FC/4] = (saveMODE<<24) | savefilesize;  //save mode and save file size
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

void Set_saveMODE(BYTE saveMODE)
{
	u32 address;
	for(address=0;address < address_max;address++)
	{
		SET_info_buffer[address] = Read_SET_info(address);
	}
	
	SET_info_buffer[address_saveMODE] = saveMODE;


	
	//save to nor 
	Save_SET_info(SET_info_buffer,0x200);
}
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
    Bank_Switching(0);
    int ok=op==OP_LOAD?bzLoad(name):bzBackup(name,Get_savefilesize(pNorFS[index].savemode));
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
	u16 keys_released;

	//TCHAR *pfilename;

	u32 key_L=0;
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
		else if(keysdown & KEY_L)
		{
			key_L = 1;	
		}
		/*else if(keys_released & KEY_L)
		{
			key_L = 0;
		}*/
		else if(keysdown & KEY_A)
		{
    	if(MENU_line==0){//boot to NOR.page
				Boot_NOR_game(show_offset,file_select,key_L);
			}
			else if(MENU_line==1){
				if (!bzConfirm("Remove from NOR?",pNorFS[show_offset+file_select].filename)) return 0;
				/*if(show_offset+file_select+1 == game_total_NOR){
					Block_Erase(gl_norOffset-pNorFS[show_offset+file_select].filesize);
				}
				else{
					DrawHZText12(gl_lastest_game,0,66,118-15,gl_color_delete_geme,1);	
					wait_btn();
				}*/
				u32 thisgame_page = pNorFS[show_offset+file_select].rompage;
				//DEBUG_printf("show_offset+file_select = %d, Block_Erase  addr =%x   " ,show_offset+file_select,thisgame_page << 17);
				
				Block_Erase(thisgame_page << 17);
				
				u32 startpage = thisgame_page - (First_game_address>>17);
				u32 pagesize = pNorFS[show_offset+file_select].filesize>>17  ;
				
				//DEBUG_printf("delete page =%x,  pagesize %x",thisgame_page, pagesize );
				//DEBUG_printf("startpage   =%x   " ,startpage);
				for(u32 page=0;page < pagesize ;page++)
				{
					//DEBUG_printf("delete page =%x" ,page);
					NOR_FAT_buffer[startpage+page] = 0x00;
				}	

				//DEBUG_printf("%x %x %x %x" ,NOR_FAT_buffer[0x1e],NOR_FAT_buffer[0x1F],NOR_FAT_buffer[0x20],NOR_FAT_buffer[0x21]);
						
				//wait_btn();

				u32 index = show_offset + file_select;
                memmove(pNorFS + index, pNorFS + index + 1,
                        (game_total_NOR - index - 1) * sizeof *pNorFS);
                memset(pNorFS + game_total_NOR - 1, 0, sizeof *pNorFS);
                Save_NORgame_info((u16*)pNorFS,sizeof(FM_NOR_FS)*0x40);
				
				Save_NOR_FAT_info();
				
				return 1;	
			}
			else if(MENU_line==2){ //
				//format all
				if (!bzConfirm("Erase ALL games on NOR?","This cannot be undone.")) return 0;
                if (!FormatNor()) return 0;
				memset(pNorFS,00,sizeof(FM_NOR_FS)*MAX_NOR);
				Save_NORgame_info((u16*)pNorFS,sizeof(FM_NOR_FS)*MAX_NOR);
			
				memset(NOR_FAT_buffer,0x0,NOR_FAT_SIZE);
				Save_NOR_FAT_info();
				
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
static void Show_NOR_error(u32 result)
{
    Clear(0,140,240,20,gl_color_cheat_black,1);
    DrawHZText12(result == 3 ? (char*)nor_error : result==4 ? "Verify failed" : "NOR or SD error",0,4,144,gl_color_text,1);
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
				if((gl_reset_on/* |  gl_rts_on| gl_sleep_on*/| gl_cheat_on) == 0)	{
				 //do nothing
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
	UINT ret;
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
                if (res && res != 2) { Show_NOR_error(res); return 0; }
		if(res==2)
		{
			bzSpace();
		}	
		//SetRompageWithHardReset(0x200,key_L);
		return 2; //return NOR list
	}		
	else {	//gba file
		if(old_Save_num != Save_num){
			error_num = Make_mde_file(pfilename,Save_num);
			if(error_num == 2){
				Show_error_num(error_num);
				return 0;
			}
		}
		
		f_chdir(currentpath);//return to game folder
		res = Check_game_RTS_FAT(pfilename,1);//game FAT
		if(res == 0xffffffff){
			error_num = 1;
			Show_error_num(error_num);
			return 0;
		}
		//DEBUG_printf(" 03");
  	switch(MENU_line){
	    case 0://WRITE TO NOR CLEAN    	   	
	    	f_chdir(currentpath);//return to game folder
				res = Loadfile2NOR(pfilename, gl_norOffset,0x0,SAVEMODE);
                if (res && res != 2) { Show_NOR_error(res); return 0; }
				if(res==0)//ok
				{
					if(pNorFS[game_total_NOR].rompage == (First_game_address >> 17))//first game need set saveMODE
					{
						Set_saveMODE(SAVEMODE);
					}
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
				u32 needpatch = 0;
				if((gl_reset_on==1) || (gl_cheat_on==1))		    	
	    	{      				
					//get the location of the patch
					res = f_open(&gfile,pfilename, FA_READ);	
					if(res==FR_OK){
						f_lseek(&gfile, (gamefilesize-1)&0xFFFE0000);
						f_read(&gfile, pReadCache, 0x20000, &ret);
						f_close(&gfile);
						SetTrimSize(pReadCache,gamefilesize,0x20000,0x1,SAVEMODE);
					}
					needpatch = 1;
				}
				res = Loadfile2NOR(pfilename, gl_norOffset,needpatch,SAVEMODE);
                if (res && res != 2) { Show_NOR_error(res); return 0; }
				if(res==0)
				{
					if(pNorFS[game_total_NOR].rompage == (First_game_address >> 17))//first game need set saveMODE
					{
						Set_saveMODE(SAVEMODE);
					}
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
