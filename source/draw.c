/* Modified by Breeze contributors from EZ-FLASH Air 1.06 (ceab997). */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <gba_base.h>
#include <gba_dma.h>
#include <string.h>

#include "ez_define.h"
#include "latin6x12.h"
#include "ezkernel.h"
#include "draw.h"

int current_y = 1;
extern u8 pReadCache [MAX_pReadCache_size]EWRAM_BSS;
//******************************************************************************
void IWRAM_CODE Clear(u16 x, u16 y, u16 w, u16 h, u16 c, u8 isDrawDirect)
{
	u16 *p;
	u16 yi,ww,hh;
    
	if(isDrawDirect)
		p = VideoBuffer;
	else
		p = Vcache;

    if(x>=240 || y>=160 || !w || !h)return;
    hh = (y+h>160)?160:(y+h);
    ww  = (x+w>240)?(240-x):w;

    // Progress and dialogs may render while a complete game block is staged.
    // Never use pReadCache as scratch for the fill source.
    volatile u16 fill = c;
    for (yi=y; yi<hh; ++yi) {
        DMA_Copy(3, &fill, p + yi*240 + x, DMA_SRC_FIXED | DMA16 | ww);
    }
}
//******************************************************************************
void IWRAM_CODE ClearWithBG(u16* pbg,u16 x, u16 y, u16 w, u16 h, u8 isDrawDirect)
{
	u16 *p;
	u16 yi,ww,hh;
    
	if(isDrawDirect)
		p = VideoBuffer;
	else
		p = Vcache;

    if(x>=240 || y>=160 || !w || !h)return;
    hh = (y+h>160)?160:(y+h);
    ww  = (x+w>240)?(240-x):w;

	for(yi=y; yi < hh; yi++)
		dmaCopy(pbg+yi*240+x,p+yi*240+x,ww*2);       
}
//******************************************************************************
void IWRAM_CODE DrawPic(u16 *GFX, u16 x, u16 y, u16 w, u16 h, u8 isTrans, u16 tcolor, u8 isDrawDirect)
{
	u16 *p,c;
	u16 xi,yi,ww,hh;

	if(isDrawDirect)
		p = VideoBuffer;
	else
		p = Vcache;
		
  if(x>=240 || y>=160 || !w || !h)return;
  hh = (y+h>160)?160:(y+h);
  ww  = (x+w>240)?(240-x):w;	
	
	if(isTrans)
	{
		for(yi=y; yi < hh; yi++)
			for(xi=x;xi<x+ww;xi++)
			{
				c = GFX[(yi-y)*w+(xi-x)];
				if(c!=tcolor)
					p[yi*240+xi] = c;
			}
	}
	else
	{
		for(yi=y; yi < hh; yi++)
			dmaCopy(GFX+(yi-y)*w,p+yi*240+x,ww*2);
	}
}
//---------------------------------------------------------------------------------
void DrawHZText12(char *str, u16 len, u16 x, u16 y, u16 c, u8 isDrawDirect)
{
    u16 *dst = isDrawDirect ? VideoBuffer : Vcache;
    if (y > 148 || x > 234) return;
    // Keep FatFs and stored paths in their original CP936 byte encoding.
    // Count input bytes separately from displayed Latin glyphs.
    for (unsigned i = 0; (!len || i < len) && x <= 234 && str[i]; ) {
        unsigned ch = (u8)str[i++];
        unsigned glyph = (ch >= 32 && ch <= 126 ? ch : '?') - 32;
        if (ch >= 0x81 && ch <= 0xfe && (!len || i < len) &&
            (u8)str[i] >= 0x40 && (u8)str[i] != 0x7f && (u8)str[i] <= 0xfe) {
            unsigned code = (ch << 8) | (u8)str[i++];
            for (unsigned k = 0; k < sizeof accentCodes / sizeof *accentCodes; k++)
                if (accentCodes[k] == code) glyph = 95 + k;
        }
        for (unsigned row = 0; row < 12; row++) {
            u8 bits = latin6x12[glyph][row];
            for (unsigned col = 0; col < 6; col++)
                if (bits & (0x80 >> col)) dst[(y + row) * 240 + x + col] = c;
        }
        x += 6;
    }
}

void DEBUG_printf(const char *format, ...)
{
    char str[128];
    va_list va;
    va_start(va, format);
    vsnprintf(str, sizeof str, format, va);
    va_end(va);

		if(current_y==1)
			{
				
				Clear(0, 0, 240, 160, 0x0000, 1);
			}

    DrawHZText12(str,0,0,current_y, RGB(31,31,31),1);
    
    //free(str);

    current_y += 12;
    if(current_y>150) 
    {
    	wait_btn();
    	current_y=1;
    }
}
//---------------------------------------------------------------------------------
void ShowbootProgress(char *str)
{
	u8 str_len = strlen(str); 	
	Clear(60,160-15,120,15,gl_color_cheat_black,1);	
	DrawHZText12(str,0,(240-str_len*6)/2,160-15,gl_color_text,1);	
}
