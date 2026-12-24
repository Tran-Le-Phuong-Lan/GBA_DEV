#include "Irq_tonc.h"
#include "Sound_tonc.h"
#include "tonc_types.h"

void IrqNull() {}

// Call this every frame to fill the buffer. It can be
// called anywhere as long as it happens once per frame.
void SndMix() {
  s32 i, curChn;

  // If you want to use a higher frequency than 18157,
  // you'll need to make this bigger.
  // To be safe, it would be best to set it to the buffer
  // size of the highest frequency we allow in freqTable
  s16 tempBuffer[304]= {0};

  // zero the buffer
  // i = 0;
  // Dma3(tempBuffer, &i, sndVars.mixBufferSize * sizeof(s16) / 4, 0x8500);
  // s16 clear_tempBuffer[304]={0};
  // Dma3(tempBuffer, clear_tempBuffer, (sndVars.mixBufferSize * 2 / 4), 0x8500);


  for (curChn = 0; curChn < SND_MAX_CHANNELS; curChn++) {
    SOUND_CHANNEL *chnPtr = &sndChannel[curChn];

    // check special active flag value
    if (chnPtr->data != 0) {
      // this channel is active, so mix its data into the intermediate buffer
      for (i = 0; i < sndVars.mixBufferSize; i++) {
        // mix a sample into the intermediate buffer
        tempBuffer[i] += chnPtr->data[chnPtr->pos >> 12] * chnPtr->vol;
        chnPtr->pos += chnPtr->inc;

        // loop the sound if it hits the end
        if (chnPtr->pos >= chnPtr->length) {
          // check special loop on/off flag value
          if (chnPtr->loopLength == 0) {
            // disable the channel and break from the i loop
            chnPtr->data = 0;
            i = sndVars.mixBufferSize;
          } else {
            // loop back
            while (chnPtr->pos >= chnPtr->length) {
              chnPtr->pos -= chnPtr->loopLength;
            }
          }
        }
      } // end for i = 0 to bufSize
    }   // end data != 0
  }     // end channel loop

  // now downsample the 16-bit buffer and copy it into the actual playing buffer
  for (i = 0; i < sndVars.mixBufferSize; i++) {
    // >>6 to divide off the volume, >>2 to divide by 4 channels
    // to prevent overflow. Could make a define for this up with
    // SOUND_MAX_CHANNELS, but I'll hardcode it for now
    sndVars.curMixBuffer[i] = tempBuffer[i] >> 8;
  }

} // SndMix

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

  SndMix();
}
