#pragma once
#include <gba_base.h>
#ifdef BREEZE_LYNX
#define BZ_VERSION "Breeze 0.15.6 / T15.6"
#elif defined(BREEZE_S8)
#define BZ_VERSION "Breeze T15.6 / S8"
#else
#define BZ_VERSION "Breeze T15.6 / B1"
#endif
#define BZ_BG RGB(2,3,6)
#define BZ_PANEL RGB(4,6,10)
#define BZ_MUTED RGB(18,22,26)
#define BZ_INK RGB(29,30,31)
#define BZ_GOLD RGB(31,24,9)
#define BZ_ERR RGB(31,14,14)
extern u16 bzAccent;
extern int bzDemo;
extern u32 game_total_NOR, game_total_SD, folder_total;
extern char currentpath[];
void bzBrowser(int demo);
void bzHeader(int page);
void bzText(const char *s,int x,int y,u16 color);
void bzNotice(const char *line,const char *detail);
int bzConfirm(const char *line,const char *detail);
int bzConfirmFile(const char *heading,const char *prompt,const char *path);
void bzRecent(char *file);
void bzWriteProgress(u32 done, u32 total);
int bzVerify(void);
int bzOwnsFram(u32 index);
enum { NOR_PLAY, NOR_CHECK, NOR_REMOVE, NOR_FORMAT, NOR_SAVES, NOR_MODE_B };
void bzCheckReads(u32 index);
void bzCheckAll(void);
void bzCheckSD(u32 index,const char *path);
int bzDuplicate(const char *filename);
void bzSpace(void);
#define BZ_UNKNOWN_SIZE 0xffffffffu
void bzManager(const char *game,int index,int sdPosition,int modeB);
int bzList(const char *,const char **,int,int);
unsigned bzPress(void);
char *bzInstallName(char *source);
int bzSeparate(unsigned position,const char *game);
int bzNameEqual(const char *a,const char *b);
int bzFileStatus(const char *path);
int bzSaveName(char *name,const char *game);
int bzBackup(const char *filename,u32 bytes);
int bzLoad(const char *filename,u32 bytes);
int bzPrepareSave(const char *name,const char *game);
int bzCreate(const char *filename,u32 bytes);
int bzRecover(const char *filename);
void bzPending(void);
void bzHelp(void);
void bzSplash(void);
void bzResetState(void);
void bzStatus(const char *s);
int bzCompareBlock(u32 address, const u8 *buffer);
int bzRestoreSlot(const char *s,int slot,u32 expected);
