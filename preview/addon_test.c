// mGBA-only installer harness. The fixture follows this program in the ROM.
// Export changed words through VRAM so the host can boot the exact result.
#include <gba.h>
#include <string.h>
#include "ezkernel.h"
#include "GBApatch.h"
#include "showcht.h"

u8 pReadCache[MAX_pReadCache_size] EWRAM_BSS;
u8 GAMECODE[4] __attribute__((aligned(4)));
u16 gl_reset_on = 1, gl_cheat_on = 1;
u32 gl_cheat_count;
ST_entry pCHEAT[1];

static const u8 *const image = (const u8 *)0x08100000;
static const u32 *const args = (const u32 *)0x080ffff8;
static volatile u32 *const out = (volatile u32 *)0x06000000;
static FIL file;
void *fake_heap_end;

FRESULT f_lseek(FIL *fp, FSIZE_t offset)
{
    if (offset > args[0] || args[1] == 1) return FR_DISK_ERR;
    fp->fptr = offset;
    return FR_OK;
}

FRESULT f_read(FIL *fp, void *buf, UINT n, UINT *got)
{
    if (n > args[0] - fp->fptr) return FR_DISK_ERR;
    if (args[1] == 2 && fp->fptr != 0) n--;
    memcpy(buf, image + fp->fptr, n);
    *got = n;
    fp->fptr += n;
    return FR_OK;
}

static int install(void)
{
    u32 size = args[0], writeSize, count = 0;
    u32 *page = (u32 *)pReadCache;
    memcpy(GAMECODE, image+0xac, 4);
    if (!PlanNorPatch(image+((size-1)&~0x1ffff), size, 0x11, &writeSize)) return 5;
    int result = CheckNorIrq(&file, size);
    if (result) return result;
    for (u32 start = 0; start < writeSize; start += sizeof pReadCache) {
        u32 n = start < size ? size-start : 0;
        if (n > sizeof pReadCache) n = sizeof pReadCache;
        memcpy(pReadCache, image+start, n);
        memset(pReadCache+n, 0xff, sizeof pReadCache-n);
        PatchInternal(page, n, start);
        GBApatch_NOR(page, sizeof pReadCache, start);
        for (u32 i = 0; i < sizeof pReadCache/4; i++) {
            u32 old = i < n/4 ? ((const u32 *)(image+start))[i] : 0xffffffff;
            if (page[i] == old) continue;
            if (count >= 4096) return 99;
            out[4+count*2] = start+i*4;
            out[5+count*2] = page[i];
            count++;
        }
    }
    out[2] = writeSize;
    out[3] = count;
    return 0;
}

int main(void)
{
    out[1] = install();
    out[0] = 0x54455354;
    for (;;) {}
}
