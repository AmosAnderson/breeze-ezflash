#include <stdio.h>
#include <stdlib.h>
#include <gba_base.h>
#include <string.h>
#include <gba_dma.h>

#include "ez_define.h"
#include "draw.h"
#include "GBApatch.h"
#include "gba_nes_patch.h"
#include "ezkernel.h"
#include "reset_table.h"
#include "lang.h"
#include "showcht.h"
#include "Ezcard_OP.h"



u32 windows_offset;
u32 is_NORpatch;
u32 g_Offset;
u32 is_Nes;
u32 Nes_index;
u32 Nes_index_17_patch;
u32 iTrimSize;
u32 EA_offset;

u32 w_reset_on;
u32 w_rts_on;
u32 w_sleep_on;
u32 w_cheat_on;

SPatchInfo2 iPatchInfo2[EMax];
u32 iCount2;
extern ST_entry pCHEAT[];

#define sizeofa(array) (sizeof(array)/sizeof(array[0]))
#define PATCH_WINDOW 0x20000u
#define PATCH_RESERVE 0x2000u
#define PATCH_LIMIT 0x2000000u

u32 spend_address;
//------------------------------------------------------------------
void Write(u32 romaddress, const u8* buffer, u32 size)
{
    u32 local = romaddress - windows_offset;
    if (!is_NORpatch || local >= PATCH_WINDOW || size > PATCH_WINDOW - local) return;
    memcpy(pReadCache + local, buffer, size);
}
//------------------------------------------------------------------
bool IWRAM_CODE PatchDragonBallZ(u32 *Data)
{
  bool res=false;
	const u32 game_codes_DragonBallZ[]=
	{
	  0x45464c42, //2 Games in 1 - Dragon Ball Z - The Legacy of Goku I & II (USA).gba
	  0x50474c41, //Dragon Ball Z - The Legacy of Goku (Europe) (En,Fr,De,Es,It).gba
	  0x45474c41, //Dragon Ball Z - The Legacy of Goku (USA).gba
	  0x50464c41, //Dragon Ball Z - The Legacy of Goku II (Europe) (En,Fr,De,Es,It).gba
	  0x45464c41, //Dragon Ball Z - The Legacy of Goku II (USA).gba
	  0x4a464c41,  //Dragon Ball Z - The Legacy of Goku II International (Japan).gba

	  0x45593241   //1928 - Top Gun - Combat Zones(US).gba
	  
	};
  const u32 patch_1_offsets[]=
  {
    0x033C,
    0x0340,
    0x0356,
    0x035A,
    0x035E,
    0x0384,
    0x0388,
    0x494C,
    0x4950,
    0x4978,
    0x497C,
    0x998E,
    0x9992
  };
  const u32 patch_2_offsets[]=
  {
    0x356,
    0x35e,
    0x37e,
    0x382
  };
  s32 index_DragonBallZ=-1;
  for(u32 ii=0;ii<sizeofa(game_codes_DragonBallZ);ii++)
  {
    if( *(u32*)GAMECODE==game_codes_DragonBallZ[ii])
    {
      index_DragonBallZ=ii;
      break;
    }
  }
  if( index_DragonBallZ!=-1)
  {
    u16 patch=0;
    res=true;
    switch( index_DragonBallZ)
    {
      case 0: //2in1 us
        for(u32 ii=0;ii<sizeofa(patch_2_offsets);ii++)
        {
          Write(patch_2_offsets[ii]+0x40000,(u8*)&patch,sizeof(patch));
        }
        patch=0x1001;
        Write(0xbb9016,(u8*)&patch,sizeof(patch));
        break;
      case 1: //I eu
        patch=0x46c0;
        for(u32 ii=0;ii<sizeofa(patch_1_offsets);ii++)
        {
          Write(patch_1_offsets[ii],(u8*)&patch,sizeof(patch));
        }
        break;
      case 2: //I us
        for(u32 ii=0;ii<sizeofa(patch_2_offsets);ii++)
        {
          Write(patch_2_offsets[ii],(u8*)&patch,sizeof(patch));
        }
        break;
      case 3: //II eu
        patch=0x1001;
        Write(0x6f42b2,(u8*)&patch,sizeof(patch));
        break;
      case 4: //II us
        patch=0x1001;
        Write(0x3b8e9e,(u8*)&patch,sizeof(patch));
        break;
      case 5: //II jp
        patch=0x1001;
        Write(0x3fc8f6,(u8*)&patch,sizeof(patch));
        break;
      case 6: //1928 - Top Gun - Combat Zones(US).gba
    	patch=0x3401;
	    Write(0x088816,(u8*)&patch,sizeof(patch));
    	patch=0x46c0; //only need one
	    Write(0x088814,(u8*)&patch,sizeof(patch));
	    Write(0x088932,(u8*)&patch,sizeof(patch));
	    Write(0x088938,(u8*)&patch,sizeof(patch));
	    Write(0x08893C,(u8*)&patch,sizeof(patch));
	    Write(0x08897C,(u8*)&patch,sizeof(patch));
	    Write(0x088982,(u8*)&patch,sizeof(patch));
	    Write(0x088986,(u8*)&patch,sizeof(patch));
	    Write(0x088988,(u8*)&patch,sizeof(patch));
	    break;
      default:
        res=false;
        break;
    }
  }
  return res;
}
//------------------------------------------------------------------
void IWRAM_CODE CheckNes(u32 *Data)
{
  is_Nes = 0;
  u32 jump=Data[0];
  if((jump&0xff000000)==0xea000000)
  {
		Nes_index=(jump&0xffffff)+2;
        // The signature and both possible pointer words must be in this page.
        if (Nes_index + 18 >= PATCH_WINDOW / 4) return;
		if((Data[Nes_index]&0xffffff00)==0xe28f5000&& \
		   Data[Nes_index+1]==0xe8b503d3&&\
		   Data[Nes_index+2]==0xe129f007&&\
		   Data[Nes_index+3]==0xe281deba&&\
		   Data[Nes_index+4]==0xe129f008&&\
		   Data[Nes_index+5]==0xe281debe&&\
		   Data[Nes_index+6]==0xe129f009&&\
		   Data[Nes_index+7]==0xe281dc0b&&\
		   Data[Nes_index+8]==0xe92d0003&&\
		   Data[Nes_index+9]==0xef110000&&\
		   Data[Nes_index+10]==0xe8bd8001)
		{
			if(Data[Nes_index]==0xe28f503c)
				is_Nes = 1;
			else if (Data[Nes_index]==0xe28f5040)
				is_Nes = 2;    		
		}
		else
			is_Nes = 0;
  }
}
//------------------------------------------------------------------
bool PatchNes(u32 *Data)
{
  bool res=false;
  if(is_Nes)
  {
      res=true;
      u32 patch=0xea000000|(0x3fdf5-Nes_index);
      Write(36+Nes_index*4,(u8*)&patch,sizeof(patch));
      Write(0xff800,gba_nes_patch_bin,0x340);
      static int marker;
      if (windows_offset == 0) {
          marker = 0;
          Nes_index_17_patch = Data[Nes_index+17+is_Nes-1];
      }
      // The marker may live in a page before the one receiving the patch.
      u32 local = Nes_index_17_patch - 0x08000004u - windows_offset;
      if (local < PATCH_WINDOW && !(local & 3)) marker = Data[local/4] == 0x3032;
      Write(0xff840,(u8*)&Nes_index_17_patch,sizeof(patch));
      if(marker)
      {
        patch=0x060000f8;
        Write(0xff86c,(u8*)&patch,sizeof(patch));
      }
  }
  return res;
}
//---------------------------------------------------------------------------------
void Add2(u32 anOffset, u32 aValue)
{
	if (iCount2<(EMax))
	{
		anOffset = anOffset+ g_Offset ;
		SPatchInfo2 info = { anOffset,aValue };
		iPatchInfo2[iCount2++] = info;
	} 
}
//------------------------------------------------------------------
void IWRAM_CODE PatchInternal(u32* Data,int iSize,u32 offset)
{
  u32 search_size=iSize/4;
  g_Offset = offset/4;
  if(offset==0)
  {
	  EA_offset = Data[0] & 0xFFFFFF;
	  
	  iCount2 = 0;
	  memset(iPatchInfo2, 0x00, sizeof(iPatchInfo2));//2025
  }
  
  for(u32 ii=0;ii<search_size;ii++)
  {
    switch(Data[ii])
    {
      case 0x3007FFC: // IRQ handler
        {
          Add2(ii, 0x3007FF4);//0x3007FFC的位置
        }
        break;
      case 0x3FFFFFC: // IRQ handler
        {
          Add2(ii, 0x3007FF4);
        }
        break;
    }
  }
}
//------------------------------------------------------------------
static u32 patchBytes(void)
{
    if (gl_cheat_count > MAX_CHEAT_CODES) return 0;
    u32 size = (u8 *)no_CHEAT_end - (u8 *)CHEAT_ReplaceIRQ_start + gl_cheat_count * 8;
    return size <= PATCH_RESERVE ? size : 0;
}

// Plan the complete image before reserving NOR or replacing the entry branch.
// tail holds only the bytes actually read from the last 128 KiB page.
int PlanNorPatch(const u8 *tail, u32 romsize, BYTE saveMODE, u32 *writeSize)
{
    u32 size = patchBytes();
    if (!size || romsize < 0xc0 || romsize > PATCH_LIMIT) return 0;

    u32 page = (romsize - 1) & ~(PATCH_WINDOW - 1);
    u32 count = romsize - page;
    iTrimSize = (romsize + 15) & ~15u;
    if (count > 1) {
        // Preserve the stock padding scan, skipping the final byte.
        u32 i = count - 2;
        u32 stop = i > PATCH_RESERVE + 16 ? i - PATCH_RESERVE - 16 : 0;
        u8 fill = tail[i];
        while (i > stop && tail[i] == fill) --i;
        u32 trimmed = (page + i + 4 + 16) & ~15u;
        if (trimmed >= 0xc0 && trimmed < iTrimSize) iTrimSize = trimmed;
    }
    if ((iTrimSize & (PATCH_WINDOW - 1)) + size > PATCH_WINDOW)
        iTrimSize = page + PATCH_WINDOW;

    Patch_SpecialROM_TrimSize();
    // Known-game offsets can be outside a shortened copy of the ROM.
    if (iTrimSize > PATCH_LIMIT - size ||
        (iTrimSize & (PATCH_WINDOW - 1)) + size > PATCH_WINDOW ||
        (iTrimSize & ~(PATCH_WINDOW - 1)) > page + PATCH_WINDOW) return 0;
    if ((saveMODE == 0x21 || saveMODE == 0x22) && romsize <= 0x1000000 &&
        iTrimSize + size > 0x1000000) return 0;

    *writeSize = iTrimSize + size > romsize ? iTrimSize + size : romsize;
    return 1;
}
//------------------------------------------------------------------
void Patch_B_address(void)
{
	if (!iCount2) return;
	//u32 B_install_handler;

	for (u32 ii = 0; ii<iCount2; ii++)
	{
		Write(iPatchInfo2[ii].iOffset*4, (u8*)&(iPatchInfo2[ii].iValue), sizeof(iPatchInfo2[ii].iValue));
	}	
}
//------------------------------------------------------------------
void Patch_Reset_Cheat(u32 *Data)
{	    
	Patch_B_address();
    u32 copysize = patchBytes();
    if (!copysize || iTrimSize - windows_offset >= PATCH_WINDOW) return;
	u32 Return_address = 0x8000000+ EA_offset*4 + 8;
		
  u8 * p_patch_start  = (u8*)CHEAT_ReplaceIRQ_start;
  u8 * p_patch_end 		= (u8*)CHEAT_ReplaceIRQ_end;
  u8 * p_patch_Return_address_L  = (u8*)CHEAT_Return_address_L;

  u8* patchbuffer = (u8*)_UnusedVram ;
  u32 Return_address_offset = p_patch_Return_address_L-p_patch_start;

  dmaCopy((void*)p_patch_start,patchbuffer, p_patch_end-p_patch_start);
  *(vu32*)(patchbuffer+Return_address_offset) = Return_address;//修改gba_sleep_patch_bin里面的返回地址

  if(spend_address != 0x0){
  	*(vu32*)(patchbuffer+Return_address_offset+4) = spend_address;
	}	

	//cheat
	
	u32 cheat_count_offset = (u8*)Cheat_count - p_patch_start;		
	*(vu32*)(patchbuffer+cheat_count_offset) = gl_cheat_count;	
	
	u32 cheat_offset = (u8*)CHEAT - p_patch_start;

	for (u32 ii = 0; ii<gl_cheat_count; ii++)
	{
		if(pCHEAT[ii].address >= 0x40000)
		{
			*(vu32*)(patchbuffer+cheat_offset+8*ii) = ((pCHEAT[ii].address)&0x7FFF) + 0x3000000;	
		}
		else
		{
			*(vu32*)(patchbuffer+cheat_offset+8*ii) = ((pCHEAT[ii].address)&0x3FFFF) + 0x2000000;	
		}
		*(vu32*)(patchbuffer+cheat_offset+8*ii+4) = pCHEAT[ii].VAL;	
		//DEBUG_printf("%x=%x", *(vu32*)(patchbuffer+cheat_offset+8*ii),*(vu32*)(patchbuffer+cheat_offset+8*ii+4));
	}

	Write(iTrimSize, patchbuffer,copysize);
}
//------------------------------------------------------------------
//------------------------------------------------------------------
u32 Get_spend_address(u32* Data)
{
	u32 ii;	
	u32 offset;
	u32 updown;
	
  u32 search_size=0x5000/4; 
  for(ii=0;ii<search_size;ii++)
  {
		u32 word1 = Data[ii] & 0xFFFF001F;
		u32 word2 = Data[ii+1];
		if (word1 == 0xE3A0001F)
		{
			if ((word2 == 0xE129F000) || (word2 == 0xE121F000) )
			{
				offset= Data[ii + 2] & 0xFFF;
				updown = Data[ii + 2] & 0x00F00000;
				break;
			}
		}
  }
  if(ii == search_size) 
  {
  	return 0;//Find_spend_address_SpecialROM(Data); 
  }
  
  u32 address;
  if(updown == 0x00900000)
		address = ii*4 + offset+16;
	else if (updown == 0x00100000 && offset <= ii*4 + 16)
		address = ii*4 + 16 - offset;
	else
		return 0;
    if (!address || (address & 3) || address >= PATCH_WINDOW) return 0;
  
  if(	(Data[address/4] > 0x03007E80) /*|| (Data[address/4] == 0x03007E00)*/ || (Data[address/4] == 0x0203FFFC) )
  {
  	Data[address/4] = Data[address/4] - 0x80; 
  	return (Data[address/4]);
  }
  else 
  	return 0;	
}
//------------------------------------------------------------------
//------------------------------------------------------------------
void GBApatch_Cleanrom_NOR(u32* address,u32 offset)
{
	windows_offset = offset;
	is_NORpatch = 1;
	if(offset==0)
  {
		CheckNes(address);
	}
	PatchNes(address);
	PatchDragonBallZ(address);
	//Check_Fire_Emblem();
}
//------------------------------------------------------------------
void GBApatch_NOR(u32* address,int filesize,u32 offset)
{
	windows_offset = offset;
	is_NORpatch = 1;
  if(offset==0)
  {
	  CheckNes(address);
	  EA_offset = address[0] & 0xFFFFFF;
	  
		u32 B_install_handler;
		B_install_handler = 0xEA000000|((iTrimSize-8)/4);
		Write(0,(u8*)&B_install_handler , 4); //B
		spend_address = Get_spend_address(address);
		
		Patch_somegame(address);
  }
	PatchNes(address);
	PatchDragonBallZ(address);

	if(  (gl_cheat_on == 1) || (gl_reset_on == 1)   ) 
	{
		Patch_Reset_Cheat(address);
	}
}
//------------------------------------------------------------------
void make_pat_name(TCHAR*patnamebuf,TCHAR* gamefilename)
{
	memcpy(patnamebuf,gamefilename,100);
	u32 len=strlen(patnamebuf);
	patnamebuf[len-3] = 'p';
	patnamebuf[len-2] = 'a';
	patnamebuf[len-1] = 't';	
}
//------------------------------------------------------------------
//------------------------------------------------------------------
void Make_pat_file(TCHAR* gamefilename)
{
	u32 res;
	u32 written;
	u32 w_buffer[16];
	
	res = f_mkdir("/PATCH");
	res=f_chdir("/PATCH");
	
	memset(w_buffer, 0x00, sizeof(w_buffer));

	if(res == FR_OK){
		TCHAR patnamebuf[100];	
		make_pat_name(patnamebuf,gamefilename);

		res = f_open(&gfile,patnamebuf, FA_WRITE | FA_OPEN_ALWAYS);
		if(res == FR_OK)
		{	
			f_lseek(&gfile, 0x0000);
			res=f_write(&gfile, (void*)iPatchInfo2, sizeof(iPatchInfo2), (UINT*)&written);
			w_buffer[0] = is_NORpatch;
			w_buffer[1] = windows_offset;
			w_buffer[2] = is_Nes;
			w_buffer[3] = Nes_index;
			w_buffer[4] = g_Offset;
			w_buffer[5] = iCount2;
			w_buffer[6] = iTrimSize;
			w_buffer[7] = EA_offset;

			w_buffer[8] = gl_reset_on;
			//w_buffer[9] = gl_rts_on;
			//w_buffer[10] = gl_sleep_on;
			w_buffer[11] = gl_cheat_on;
					
			res=f_write(&gfile, (void*)w_buffer, sizeof(w_buffer), (UINT*)&written);
			f_close(&gfile);
		}
	}
	res=f_chdir("/");
}
//------------------------------------------------------------------
#define MDE_PATH_SIZE (sizeof SAVER_FOLDER + 100)
static int make_mde_name(TCHAR *path, const TCHAR *game)
{
    size_t len = strlen(game);
    if (len <= 4 || len >= 100 || game[len - 4] != '.') return 0;
    memcpy(path, SAVER_FOLDER "/", sizeof SAVER_FOLDER);
    memcpy(path + sizeof SAVER_FOLDER, game, len - 3);
    memcpy(path + sizeof SAVER_FOLDER + len - 3, "mde", 4);
    return 1;
}
u8 Check_mde_file(TCHAR *gamefilename)
{
    TCHAR path[MDE_PATH_SIZE];
    UINT n=0;
    if(!make_mde_name(path,gamefilename) || f_open(&gfile,path,FA_READ)!=FR_OK)return 0;
    u8 mode=0;
    int ok=f_read(&gfile,&mode,1,&n)==FR_OK && n==1 && mode<=5;
    f_close(&gfile);
    return ok?mode:0;
}
u8 Make_mde_file(TCHAR *gamefilename,u8 Save_num)
{
    TCHAR path[MDE_PATH_SIZE];
    if (Save_num > 5 || !make_mde_name(path,gamefilename)) return 2;
    FRESULT res = f_mkdir(SAVER_FOLDER);
    if (res != FR_OK && res != FR_EXIST) return 2;
    if (f_open(&gfile,path,FA_WRITE | FA_OPEN_ALWAYS) != FR_OK) return 2;
    u8 data[16] = {Save_num};
    UINT written = 0;
    int ok = f_write(&gfile,data,sizeof data,&written) == FR_OK && written == sizeof data;
    return f_close(&gfile) == FR_OK && ok ? 0 : 2;
}
//------------------------------------------------------------------
u32 use_internal_engine(u8 gamecode[])
{
	u32 i;
	u32 count0x3007FFC=0;
	u32 result=0;
	
	g_Offset = 0;
	
	dmaCopy((void*)reset_table, (void*)pReadCache, sizeof(reset_table));
	for(i=0;i<sizeof(reset_table)/4;i++)
	{
		count0x3007FFC = ((vu32*)pReadCache)[i+1];				

		if( ((vu32*)pReadCache)[i] == *(vu32*)gamecode )
		{	
			result =1;			
			break;
		}
		i += (count0x3007FFC+1);
	}	
	if(result==0)	return 0;
		
	#ifdef DEBUG
		//DEBUG_printf("%d: %X VS %X %x",i,((vu32*)pReadCache)[i],*(vu32*)gamecode,count0x3007FFC);
		//wait_btn();	
	#endif
	i += 2;
	iCount2 = 0;
  for(u32 ii=0;ii<count0x3007FFC;ii++)
  {
      Add2(((vu32*)pReadCache)[i+ii], 0x3007FF4);//0x3007FFC offset
  }
	return result;
}
//------------------------------------------------------------------
//------------------------------------------------------------------
void Patch_SpecialROM_TrimSize(void)
{
	switch(*(u32*)GAMECODE)
	{
	case 0x4A4D4F41://1058 - Disney Sports - Motocross(JP)
	case 0x504D4F41://1068 - Disney Sports - Motocross(EU)
		iTrimSize = 0xFE3000;
		break;
	case 0x4A494442://1176 - Koinu to Issho - Aijou Monogatari(JP)
	case 0x4A324942://1741 - Koinu to Issho 2(JP)	
	case 0x454A4142://1864 - Banjo Pilot(US)
	case 0x504A4142://1899 - Banjo Pilot(EU)		
	case 0x4A324D42://2045 - Momotarou Densetsu G - Gold Deck wo Tsukure!(JP)
	case 0x4A464842://2071 - Twin Series 4 - Hamu Hamu Monster EX + F Puzzle Hamusuta(JP)		
	case 0x50514442://2214 - Donkey Kong Country 3(EU)
	case 0x45514442://2220 - Donkey Kong Country 3(US)	
	case 0x4A514442://2270 - Super Donkey Kong Country 3(JP)	
	case 0x4A564642://2286 - Twin Series 1 - Mezase Debut! Fashion Designer Monogatari + Kawaii Pet Game Gallery 2(JP)
	case 0x4A575A42://2335 - Akagi(JP)
	case 0x50385442://2342 - 2 Games in 1 - Teenage Mutant Ninja Turtles + Teenage Mutant Ninja Turtles 2 - Battle Nexus(EU)
	case 0x50384E41://2351 - Tales of Phantasia(EU)
	case 0x4A534842://2457 - Hamster Monogatari 3EX + 4 Special(JP)
	case 0x45385442://2526 - 2 Games in 1 - Teenage Mutant Ninja Turtles + Teenage Mutant Ninja Turtles 2 - Battle Nexus(US)			
		iTrimSize = 0xFE4000;
		break;
	case 0x45505342://1553 - Spider-Man 2(UE)
	case 0x58505342://1565 - Spider-Man 2(EU)		
	case 0x49505342://1657 - Spider-Man 2(IT).zip
	case 0x45585142://2618 - Superman Returns - Fortress of Solitude(UE)
		iTrimSize = 0xFE1000;
		break;
	case 0x44504C42://1815 - 2 Games in 1 - Disneys Konig der Lowen + Disneys Prinzessinnen(DE)
		iTrimSize = 0x3A9FD0;
		break;
	case 0x46504C42://1827 - 2 Games in 1 - Roi Lion, Le + Disney Princesse(FR)
		iTrimSize = 0x5ABF00;
		break;
	case 0x58424C42://1867 - 2 Games in 1 - Brother Bear + Lion King, The(EU)
		iTrimSize = 0xFFB510;
		break;
	case 0x50413542://2053 - 2 Games in 1 - Spyro - Season of Ice + Crash Bandicoot 2 - N-Tranced(EU)
		iTrimSize = 0x5E3CC0;
		break;	
	case 0x45533842://2394 - 2 Games in 1 - Spyro - Season of Ice + Spyro 2 - Season of Flame(US)
		iTrimSize = 0x7CFF00;
		break;		
	case 0x46425742://2503 - 2 Games in 1 - Disney Princesse + Frere des Ours(FR) cant work
		iTrimSize = 0x7FF000;
		break;			
	case 0x49425742://2703 - 2 Games in 1 - Disney Principesse + Koda, Fratello Orso(IT) cant work
		iTrimSize = 0x7FEC30;
		break;	
	case 0x44425742://2009 - 2 Games in 1 - Disneys Prinzessinnen + Baren Bruder(DE)
	case 0x53425742://2012 - 2 Games in 1 - Disney Princesas + Hermano Oso(ES)
		iTrimSize = 0x731000;
		break;
	case 0x53434B42://2361 - Shin-chan - Aventuras en Cineland(ES)
		iTrimSize = 0xAFF000;
		break;
	case 0x50504C42://2745 - 2 Games in 1 - Lion King, The + Disney Princess(EU)
	case 0x50425742://2780 - 2 Games in 1 - Disney Princess + Brother Bear(EU)		
		iTrimSize = 0x738000;
		break;
	case 0x4A553341://A3UJ
			iTrimSize = 0x1F90000;
		break;
	case 0x45343242://B24E 2485 - Pokemon Mystery Dungeon - Red Rescue Team(US)
			iTrimSize = 0x1FFD750;
		break;
	case 0x45555942://BYUE 2598 - Yggdra Union - We'll Never Fight Alone(US)
			iTrimSize = 0x1FFF000;
		break;
	}
}
//------------------------------------------------------------------
//------------------------------------------------------------------
void Patch_somegame(u32 *Data)
{
	u32 size = 0x7FF0;
	if( *(u32*)GAMECODE == 0x50424732 )
	{
  	for(u32 ii=0;ii<0x100;ii++)
  	{
   	 if(0x3000000==Data[ii])
    	{
    		if(0x8000 ==Data[ii+1] )
    		{
    			Write((ii+1)*4,(u8*)&size,4 );
    		}
    	}
		}
	}
}
