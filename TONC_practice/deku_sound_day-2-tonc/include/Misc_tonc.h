#ifndef MISC_H
#define MISC_H

#include <tonc.h>

// functions in Misc.c
inline void Dma3(void *dest, const void *src, u32 count, u16 flags) {
  REG_DMA3SAD = (u32)src;
  // REG_DMA[3].src = (u32*)src;
  REG_DMA3DAD = (u32)dest;
  // REG_DMA[3].dst = (u32*)dest;
  REG_DMA3CNT_L = count;
  REG_DMA3CNT_H = flags;
  // REG_DMA[3].cnt = count | flags;
}


extern u8 *htoa(u32 number);


#endif
