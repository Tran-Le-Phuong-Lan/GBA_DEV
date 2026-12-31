#include <tonc.h>
#include "title.h"



void load_gfx()
{
	// const size_t bitmap_size = titleBitmapLen / sizeof(unsigned int);
	const unsigned int *frontBitmap = titleBitmap;
	// const unsigned int *backBitmap = frontBitmap + bitmap_size;

	// int ii;
	// for(ii=0; ii<160; ii++)
	// {
	// 	memcpy32(&vid_mem_front[ii*120], &frontBitmap[ii*240/4], 240/4);
	// 	// memcpy32(&vid_mem_back[ii*120], &backBitmap[ii*144/4], 144/4);
	// }

    memcpy32(vid_mem_front, frontBitmap, titleBitmapLen /4);

	memcpy16(&pal_bg_mem[0], titlePal, titlePalLen/2);
}

int main()
{
	irq_init(NULL);
	irq_add(II_VBLANK, NULL);

	load_gfx();
	REG_DISPCNT= DCNT_MODE4 | DCNT_BG2;

    while(1)
	{
		VBlankIntrWait();
	}


	return 0;
}