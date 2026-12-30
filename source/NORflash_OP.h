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

typedef struct {
    u32 total, checked, different, mismatched, repeated;
    u32 firstAddress;
    u32 firstMismatch,expected,observed;
    u8 firstValue, secondValue;
} NorReadReport;
typedef enum { READ_INVALID, READ_CANCELLED, READ_COMPLETE } NorReadStatus;
enum {
    PAGE_READ=1, PAGE_DIFFERENT=2, PAGE_MISMATCH=4, PAGE_VERIFIED=8,
    RETRY_DIFFERENT=16, RETRY_MISMATCH=32,
    PAGE_REPEAT=RETRY_DIFFERENT|RETRY_MISMATCH
};
void NorInstallPage(u32 offset);
void NorFinishReference(u32 index);
const u32 *NorReference(u32 index);
NorReadStatus CheckNorReads(u32 index, NorReadReport *report,
                            int (*cancel)(const NorReadReport *),const u32 *expected,u8 *map);
