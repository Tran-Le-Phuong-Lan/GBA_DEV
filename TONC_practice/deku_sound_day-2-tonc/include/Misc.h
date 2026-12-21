#ifndef MISC_H
#define MISC_H

#include <tonc.h>

// input stuff. keyNew and keyOld are in Main.c
#define KEY(x) (!(keyNew & (x)))
#define KEYPRESS(x) (!(keyNew & (x)) && (keyOld & (x)))

extern u16 keyNew, keyOld;

// functions in Misc.c
inline void Dma3(void *dest, const void *src, u32 count, u32 flags) {
  // REG_DM3SAD = (u32)src;
  REG_DMA[3].src = (u32*)src;
  // REG_DM3DAD = (u32)dest;
  REG_DMA[3].dst = (u32*)dest;
  // REG_DM3CNT_L = count;
  // REG_DM3CNT_H = flags;
  REG_DMA[3].cnt = count | flags;
}


extern u8 *htoa(u32 number);


#endif
