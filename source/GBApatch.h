#include <gba_base.h>

#include "ff.h"

enum
{
	EMax = 32
};
typedef struct SPatchInfo
{
	u32 iOffset;
	u32 iValue;
}SPatchInfo2;

extern FIL gfile;


extern void CHEAT_ReplaceIRQ_start(void);
extern void CHEAT_ReplaceIRQ_end(void);
extern void CHEAT_Return_address_L(void);
extern void Cheat_count(void);
extern void CHEAT(void);
extern void no_CHEAT_end(void);

extern void Modify_address_A(void);
extern void Fire_Emblem_B_patch_start(void);
extern void Fire_Emblem_B_patch_end(void);
extern void Modify_address_B(void);
extern void Fire_Emblem_iQue_patch_start(void);
extern void Fire_Emblem_iQue_patch_end(void);

extern u32 gl_cheat_count;


void GBApatch_Cleanrom_NOR(u32* address,u32 offset);
void GBApatch_NOR(u32* address,int filesize,u32 offset);
u32  Check_pat(TCHAR* gamefilename);
void Make_pat_file(char* filename);

u8 Check_mde_file(TCHAR* gamefilename);
u8 Make_mde_file(TCHAR* gamefilename,u8 Save_num);

void Patch_SpecialROM_sheepmode(void);
u32 use_internal_engine(u8 gamecode[]);
u32 Check_cheat_file(TCHAR *gamefilename);
int PlanNorPatch(const u8 *tail, u32 romsize, BYTE saveMODE, u32 *writeSize);
u32 Find_spend_address_SpecialROM(u32* Data);
void Patch_SpecialROM_TrimSize(void);
void IWRAM_CODE PatchInternal(u32* Data,int iSize,u32 offset);

void Patch_somegame(u32 *Data);