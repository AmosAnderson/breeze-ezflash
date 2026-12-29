/* Modified by Breeze contributors from EZ-FLASH Air 1.06 (ceab997). */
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
#include "breeze.h"
#include "reset_table.h"
#include "lang.h"
#include "showcht.h"
#include "Ezcard_OP.h"



u32 windows_offset;
u32 is_NORpatch;
u32 is_Nes;
u32 Nes_index;
u32 Nes_index_17_patch;
u32 iTrimSize;
u32 EA_offset;

u32 w_reset_on;
u32 w_rts_on;
u32 w_sleep_on;
u32 w_cheat_on;

extern ST_entry pCHEAT[];

#define sizeofa(array) (sizeof(array)/sizeof(array[0]))
#define PATCH_WINDOW 0x20000u
#define PATCH_RESERVE 0x2000u
#define PATCH_LIMIT 0x2000000u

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
// Each nonempty table row describes a particular build, in word offsets.
// Resolve the entire row before erasing NOR. A page-local decision can mix
// revisions, especially when the first literal is shared by both builds.
static const int *irqSites;

static int irqLiteral(u32 value)
{
    return value == 0x03007ffc || value == 0x03fffffc;
}

static int readIrqData(FIL *file, u32 offset, void *dst, UINT bytes)
{
    UINT got;
    return f_lseek(file, offset) == FR_OK &&
           f_read(file, dst, bytes, &got) == FR_OK && got == bytes;
}

int CheckNorIrq(FIL *file, u32 romsize)
{
    u32 *words = (u32 *)pReadCache;
    irqSites = NULL;
    if (romsize < 0xc4 || romsize > PATCH_LIMIT) return 5;
    if (!readIrqData(file, 0, words, 0xc0)) return 1;
    if (words[0] >> 24 != 0xea || (words[0] & 0xffffff) + 2 >= romsize / 4)
        return 5;

    u32 code = words[0xac/4], revision = pReadCache[0xbc];
    const int *match = NULL;
    u32 rows = 0, best = 0;
    int preferred = 0, ambiguous = 0;
    for (u32 i = 0; i + 2 <= sizeofa(reset_table); ) {
        u32 game = reset_table[i], count = reset_table[i+1];
        if (count > sizeofa(reset_table) - i - 2) return 5;
        const int *row = reset_table + i + 1;
        i += count + 2;
        if (game != code || !count) continue;

        // The table has no version field and is not always in version
        // order. Use the header revision only to break a fully verified tie.
        int hint = rows++ == revision;
        u32 j;
        for (j = 1; j <= count; j++) {
            u32 site = row[j], value;
            if (site >= romsize / 4) break;
            if (!readIrqData(file, site * 4, &value, sizeof value)) return 1;
            if (!irqLiteral(value)) break;
        }
        if (j <= count) continue;
        if (count > best || (count == best && hint)) {
            match = row;
            best = count;
            preferred = hint;
            ambiguous = 0;
        } else if (count == best && !preferred && memcmp(match, row, (count+1)*sizeof *row)) {
            ambiguous = 1;
        }
    }
    if (rows) {
        if (!match || ambiguous) return 5;
        irqSites = match;
        return 0;
    }

    // Unlisted games retain the generic scan. Require at least one real
    // literal in the payload before installing the replacement entry point.
    for (u32 offset = 0; offset < romsize; offset += PATCH_WINDOW) {
        u32 bytes = romsize - offset;
        if (bytes > PATCH_WINDOW) bytes = PATCH_WINDOW;
        if (!readIrqData(file, offset, words, bytes)) return 1;
        for (u32 i = offset ? 0 : 0xc0/4; i < bytes/4; i++)
            if (irqLiteral(words[i])) return 0;
    }
    return 5;
}

void PatchInternal(u32 *data,int size,u32 offset)
{
    u32 first = offset/4, words = size/4;
    u32 count = irqSites ? (u32)irqSites[0] : words;
    for (u32 i = 0; i < count; i++) {
        u32 j = irqSites ? (u32)irqSites[i+1] - first : i;
        if (j < words && first+j >= 0xc0/4 && irqLiteral(data[j]))
            data[j] = 0x03007ff4;
    }
}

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
    u32 limit = ((saveMODE==0x21 || saveMODE==0x22 || saveMODE==0x23) &&
                 romsize<=0x1000000) ? 0x1000000 : PATCH_LIMIT;
    iTrimSize = (romsize + 15) & ~15u;
    if ((iTrimSize & (PATCH_WINDOW-1)) + size > PATCH_WINDOW)
        iTrimSize = page + PATCH_WINDOW;
    if(iTrimSize > limit-size) {
        // Never infer free space from repeated game data. At the address
        // ceiling accept only an erased suffix, including the final byte.
        iTrimSize=(romsize-size)&~15u;
        if(iTrimSize<page+16) return 0;
        for(u32 i=iTrimSize-16;i<romsize;i++)
            if(tail[i-page]!=0xff) return 0;
    }


    *writeSize = iTrimSize + size > romsize ? iTrimSize + size : romsize;
    return 1;
}
//------------------------------------------------------------------
//------------------------------------------------------------------
void Patch_Reset_Cheat(u32 *Data)
{	    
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

	//cheat
	
    u32 flags = (gl_reset_on==1) | ((gl_cheat_on==1)<<1);
    *(vu32*)(patchbuffer+((u8*)Hook_flags-p_patch_start))=flags;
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
		// The handler never relocates the game stack. Preserve all startup literals.
		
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
    if(!make_mde_name(path,gamefilename))return 0xff;
    int exists=bzFileStatus(path);
    if(!exists)return 0;
    if(exists<0 || f_open(&gfile,path,FA_READ)!=FR_OK)return 0xff;
    u8 mode=0;
    int ok=f_read(&gfile,&mode,1,&n)==FR_OK && n==1 && mode<=5;
    return f_close(&gfile)==FR_OK && ok ? mode : 0xff;
}
u8 Make_mde_file(TCHAR *gamefilename,u8 Save_num)
{
    TCHAR path[MDE_PATH_SIZE];
    if (Save_num > 5 || !make_mde_name(path,gamefilename)) return 2;
    FRESULT res = f_mkdir(SAVER_FOLDER);
    if (res != FR_OK && res != FR_EXIST) return 2;
    if (bzFileStatus(path)<0 || f_open(&gfile,path,FA_WRITE | FA_OPEN_ALWAYS) != FR_OK) return 2;
    u8 data[16] = {Save_num};
    UINT written = 0;
    int ok = f_write(&gfile,data,sizeof data,&written) == FR_OK && written == sizeof data;
    return f_close(&gfile) == FR_OK && ok ? 0 : 2;
}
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
