#pragma once
#define SM_ROOT "/SAVER/Breeze"
#define SM_IMPORT SM_ROOT "/Imports"
#define SM_SLOTS SM_ROOT "/Slots"
#define SM_SAFE SM_ROOT "/Safety"
#define SM_EXPORT SM_ROOT "/Exports"
typedef struct {
    u32 bytes,crc;
    u16 date,time;
    int state,blank;  // -1 error, 0 missing, 1 readable, 2 unsupported size
} SaveInfo;
int smValid(const char *name);
int smCompatible(const char *name,u32 size,u32 expected);
int smInfo(const char *path,u32 cartSize,SaveInfo *info);
int smImportMatch(const char *src,const char *dst);
int smPending(void);
int smHistory(const char *name);
int smSlot(const char *name,int id,char *path);
enum { SM_STORE, SM_RENAME, SM_DELETE };
int smEdit(const char *name,int id,int action,const char *label,u32 expected);
int smReplace(const char *name,const char *source,u32 expected,int cartIndex,int toCart,
              const SaveInfo *from,const SaveInfo *to);
int smFolder(const char *path);
int smExport(const char *source,const char *folder,const char *name);
int smNewSet(char *out);
