#include "Irq_tonc.h"
#include "Sound_tonc.h"

void IrqNull() {}

void SndVSync() {
  if (sndVars.activeBuffer == 1) // buffer 1 just got over
  {
    // Start playing buffer 0
    // REG_DMA[1].cnt = (u32)0;
    REG_DMA1CNT = 0x00000000;
    // REG_DMA[1].src = (u32*)sndVars.mixBufferBase;
    REG_DMA1SAD = (u32)sndVars.mixBufferBase;
    // REG_DMA[1].cnt = (u32)(DMA_DST_FIXED | DMA_REPEAT | DMA_32 | DMA_AT_REFRESH | DMA_ENABLE);
    REG_DMA1CNT_H = 0xB640;

    // Set the current buffer pointer to the start of buffer 1
    sndVars.curMixBuffer = sndVars.mixBufferBase + sndVars.mixBufferSize;
    sndVars.activeBuffer = 0;
  } else // buffer 0 just got over
  {
    // DMA points to buffer 1 already, so don't bother stopping and resetting it

    // Set the current buffer pointer to the start of buffer 0
    sndVars.curMixBuffer = sndVars.mixBufferBase;
    sndVars.activeBuffer = 1;
  }
}
