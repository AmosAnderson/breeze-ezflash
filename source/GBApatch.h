/* Modified by Breeze contributors from EZ-FLASH Air 1.06 (ceab997). */
#include <gba_base.h>

#include "ff.h"

extern FIL gfile;


extern void CHEAT_ReplaceIRQ_start(void);
extern void CHEAT_ReplaceIRQ_end(void);
extern void CHEAT_Return_address_L(void);
extern void Cheat_count(void);
extern void Hook_flags(void);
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

u8 Check_mde_file(TCHAR* gamefilename);
u8 Make_mde_file(TCHAR* gamefilename,u8 Save_num);

void Patch_SpecialROM_sheepmode(void);
u32 Check_cheat_file(TCHAR *gamefilename);
int PlanNorPatch(const u8 *tail, u32 romsize, BYTE saveMODE, u32 *writeSize);
// After PlanNorPatch, before writing any pages. Returns 0, 1 (I/O) or 5 (clean only).
int CheckNorIrq(FIL *file, u32 romsize);
void PatchInternal(u32* Data,int iSize,u32 offset);

void Patch_somegame(u32 *Data);