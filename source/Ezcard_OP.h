/* Modified by Breeze contributors from EZ-FLASH Air 1.06 (ceab997). */
#pragma once
#include <gba_base.h>

#include "ff.h"

void IWRAM_CODE SD_Disable(void);
void  SetSDControl(u16  control);
u16 IWRAM_CODE SD_Response(void);
u32 Read_SD_sectors(u32 address,u16 count,u8* SDbuffer);
u32 Write_SD_sectors(u32 address,u16 count,const u8* SDbuffer);

u16 Read_S98NOR_ID();
void IWRAM_CODE SetRompage_MODE(u16 page,u16 MODE);
void  IWRAM_CODE SetbufferControl(u16  control);
void SetPSRampage(u16 page);
void SetRampage(u16 page);
void IWRAM_CODE Progress(u16 x, u16 y, u16 w, u16 h, u16 c, u8 isDrawDirect);
void IWRAM_CODE Send_FATbuffer(u32*buffer,u32 mode);
void IWRAM_CODE SetRompageWithHardReset(u16 page,u32 bootmode);
void ReadSram(u32 address, u8* data , u32 size );
void WriteSram(u32 address, u8* data , u32 size );
int IWRAM_CODE Save_sav_info(u16 * SAV_info_buffer,u32 buffersize);
// Byte offsets are absolute across both chips, independent of the mapped bank.
typedef enum { NOR_NONE, NOR_ERASE, NOR_BUFFER, NOR_WORD, NOR_VERIFY, NOR_ID_CHECK, NOR_SD_READ } NorOperation;
typedef enum { NOR_MISMATCH, NOR_TIMEOUT, NOR_ABORT, NOR_LIMIT } NorReason;
typedef struct {
    NorOperation operation;
    NorReason reason;
    u32 offset;
    u16 expected, observed;
} NorFailure;
extern NorFailure norFailure;
int IWRAM_CODE FlashReady(vu16 *word,u16 expected,NorOperation op,u32 offset);
int IWRAM_CODE Save_info_2_NOR(u32 offset,u16 *data,u32 size);
int IWRAM_CODE Save_SET_info(u16 * SET_info_buffer,u32 buffersize);
void IWRAM_CODE Read_NORgame_info();
void IWRAM_CODE Read_NOR_FAT_info(void);

u16 IWRAM_CODE Read_SET_info(u32 offset);
u32 Loadfile2PSRAM(TCHAR *filename);
u16 IWRAM_CODE Read_FPGA_ver(void);
u32 crc32(unsigned char *buf, u32 size);
int scanPageCRC(u32 *sum);
void IWRAM_CODE Set_RTC_status(u16  status);
void IWRAM_CODE Set_LED_control(u16  status);

u16 IWRAM_CODE Read_sav_info(u32 offset);
void IWRAM_CODE Bank_Switching(u8 bank);
