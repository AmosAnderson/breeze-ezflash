#pragma once
#include <string.h>
#include "breeze.h"

enum { EMU_GG=4, EMU_SMS=5, EMU_LYNX=6 };

// The installed catalog and save namespace survive changes of build profile.
static inline u32 bzStoredType(const char *s) {
    const char *ext=strrchr(s,'.');
    if(ext && ext!=s){
        if(!strcasecmp(ext,".gba"))return 0;
        if(!strcasecmp(ext,".gbc"))return 1;
        if(!strcasecmp(ext,".gb"))return 2;
        if(!strcasecmp(ext,".nes"))return 3;
        if(!strcasecmp(ext,".lnx"))return EMU_LYNX;
        if(!strcasecmp(ext,".gg"))return EMU_GG;
        if(!strcasecmp(ext,".sms"))return EMU_SMS;
    }
    return 255;
}

static inline u32 bzNativeSize(BYTE mode) {
    switch(mode) {
        case 0x00: return 0;
        case 0x11: return 32768;
        case 0x21: return 512;
        case 0x22: case 0x23: return 8192;
        case 0x32: case 0x33: return 65536;
        case 0x31: return 131072;
        default: return BZ_UNKNOWN_SIZE;
    }
}

static inline int bzNativeModeValid(BYTE mode) {
    return mode==0x10 || bzNativeSize(mode)!=BZ_UNKNOWN_SIZE;
}

static inline int bzEntryValid(const FM_NOR_FS *entry) {
    if(!memchr(entry->filename,0,sizeof entry->filename))return 0;
    unsigned type=bzStoredType(entry->filename);
    if(type==255 || type!=entry->reserved1 || entry->have_patch>1)return 0;
    if(type)return !entry->have_patch && entry->filesize<=0x2000000 &&
        (entry->savemode==0xee || entry->savemode==0);
    return entry->filesize<=(entry->have_patch ? 0x2000000 : 0x4000000) &&
        bzNativeModeValid(entry->savemode);
}

// This predicate also runs while a different NOR bank is mapped.
static inline __attribute__((always_inline)) int bzHeaderPresent(u16 a,u16 b,u8 fixed) {
    return (a!=0xffff || b!=0xffff) && (a || b) && fixed==0x96;
}
