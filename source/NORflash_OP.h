/* Modified by Breeze contributors from EZ-FLASH Air 1.06 (ceab997). */
#include <gba_base.h>

#include "ff.h"
//---------------------------------------------------------------
//void Chip_Reset();
int Block_Erase(u32 blockAdd);
void Chip_Erase();
u32 FormatNor(void);
u32 Check_NOR_flash(void);
u32 Find_NOR_space(u32 needsize);
int IWRAM_CODE WriteFlash_with64word(u32 address, u8 *buffer, u32 size);
int CommitCatalog(void);
int RepairCatalog(void);
u32 Loadfile2NOR(TCHAR *filename, u32 NORaddress,u16 have_patch,u8 SAVEMODE);
extern const char *nor_error;