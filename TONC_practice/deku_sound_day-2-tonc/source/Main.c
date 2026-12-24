#include "Data_tonc.h"
#include "Misc_tonc.h"
#include "Sound_tonc.h"
#include <tonc.h>

IWRAM_CODE void isr_master();

const fnptr master_isrs[1]=
{
	(fnptr)isr_master
};

// ===========
// BG 0 - TEXT 
// ===========
#define CBB_0_TEXT 0  // tiles for text	
#define SBB_0_TEXT 31 // map for text

// input vars, to detect wether a button was
// pressed just now, or being held down since last frame
// u16 keyNew, keyOld;

int main() {
  s32 i;

  // // sound will actually start playing here (although the buffer
  // // is empty at this point, so you won't hear anything)
  // REG_IME = 1;
  // Init interrupts and VBlank irq.
  irq_init(master_isrs[0]);
	irq_add(II_VBLANK, SndVSync);
  // irq_add(II_VBLANK, NULL);

  SndInit(SND_FREQ_18157);

  // initialize BG for printing text
  REG_DISPCNT= DCNT_MODE0 | DCNT_BG0;

  // Init BG 0 for text on screen entries.
  tte_init_se_default(0, BG_CBB(0)|BG_SBB(31));
  // Enable TTE's console functionality
  tte_init_con();

  // print the instructions
  tte_printf("#{P:0,0}");        // Goto (72, 64).
  tte_printf("Sound example");   // Print "Hello world!"
  tte_printf("#{P:0,8}");        
  tte_printf("L/R: play sounds"); 
  tte_printf("#{P:0,16}");        
  tte_printf("B: stop all sounds");

  static int frame_cnt = 0;

  while (1) {
    // VSync();
    VBlankIntrWait();
    // update input vars
    key_poll();
    // keyOld = keyNew;
    // keyNew = REG_P1;


    // if (KEYPRESS(KEY_L)) 
    if (key_hit(KEY_L)) 
    {
      // make sure the channel is disabled first
      sndChannel[0].data = 0;

      // set up channel vars

      // Start at the start
      sndChannel[0].pos = 0;

      // Calculate the increment. The piano sample was
      // originally 8363Hz, so I've hardcoded it in here.
      // Later we'll want to make a table of info on samples
      // so it can be done automatically.
      // also, it is 12-bit fixed-point, so shift up before the divide
      sndChannel[0].inc = (8363 << 12) / 18157;

      // Set the volume to maximum
      sndChannel[0].vol = 64;

      // The length of the original sample (also 12-bit fixed-point)
      // This will go into our sample info table too
      sndChannel[0].length = 10516 << 12;

      // Set the loop length to the special no-loop marker value
      sndChannel[0].loopLength = 0;

      // Set the data. This will actually start the channel up so
      // it will be processed next time SndMix() is called
      sndChannel[0].data = (s8 *)dSndPiano;
    }


    if (key_hit(KEY_R)) 
    {
      // make sure the channel is disabled first
      sndChannel[1].data = 0;

      // set up channel vars
      sndChannel[1].pos = 0;

      // Play at 2* frequency. This is one octave above normal
      sndChannel[1].inc = (8363 * 2 << 12) / 18157;

      // Same
      sndChannel[1].vol = 64;

      // Same
      sndChannel[1].length = 10516 << 12;

      // This one will actually loop. Here, the loop start
      // position (which I checked in the MOD I ripped the
      // sample from) is 9176. So, we take length-loopStart
      // and convert to 12-bit fixed-point like everything else.
      sndChannel[1].loopLength = (10514 - 9176) << 12;

      // Same
      sndChannel[1].data = (s8 *)dSndPiano;
    }

    if (key_hit(KEY_B)) 
    {
      for (i = 0; i < SND_MAX_CHANNELS; i++) {
        // Disable all the channels by setting the special disable value
        sndChannel[i].data = 0;
      }
    }

    frame_cnt = frame_cnt +1;
    
    if (frame_cnt == 30)
    {
      // Print out some info on the screen
      tte_printf("#{P:0,32}");
      tte_printf("C0.data:");
      tte_printf("#{P:64,32}");
      tte_printf(htoa((s32)sndChannel[0].data));
      tte_printf("#{P:0,40}");
      tte_printf("C0.pos:");
      tte_printf("#{P:64,40}");
      tte_printf(htoa((s32)sndChannel[0].pos));
      tte_printf("#{P:0,48}");
      tte_printf("C0.inc:");
      tte_printf("#{P:64,48}");
      tte_printf(htoa((s32)sndChannel[0].inc));
      tte_printf("#{P:0,58}");
      tte_printf("C0.vol:");
      tte_printf("#{P:64,56}");
      tte_printf(htoa((s32)sndChannel[0].vol));
      tte_printf("#{P:0,64}");
      tte_printf("C0.len:");
      tte_printf("#{P:64,64}");
      tte_printf(htoa((s32)sndChannel[0].length));
      tte_printf("#{P:0,72}");
      tte_printf("C0.len:");
      tte_printf("#{P:64,72}");
      tte_printf(htoa((s32)sndChannel[0].loopLength));

      tte_printf("#{P:0,88}");
      tte_printf("C1.data:");
      tte_printf("#{P:64,88}");
      tte_printf(htoa((s32)sndChannel[1].data));
      tte_printf("#{P:0,96}");
      tte_printf("C1.data:");
      tte_printf("#{P:64,96}");
      tte_printf(htoa((s32)sndChannel[1].pos));
      tte_printf("#{P:0,104}");
      tte_printf("C1.inc:");
      tte_printf("#{P:64,104}");
      tte_printf(htoa((s32)sndChannel[1].inc));
      tte_printf("#{P:0,112}");
      tte_printf("C1.inc:");
      tte_printf("#{P:64,112}");
      tte_printf(htoa((s32)sndChannel[1].vol));
      tte_printf("#{P:0,120}");
      tte_printf("C1.inc:");
      tte_printf("#{P:64,120}");
      tte_printf(htoa((s32)sndChannel[1].length));
      tte_printf("#{P:0,128}");
      tte_printf("C1.loop:");
      tte_printf("#{P:64,128}");
      tte_printf(htoa((s32)sndChannel[1].loopLength));
    }

    // Fill the next sound buffer. This can be done anywhere you like.
    // It takes a while if you have many channels running,
    // so it's best to do it after you're done with everything else.
    // If you think you could get missed frames, you might want to
    // do this in your VBlank function, just so you know for sure
    // it will happen every frame.
    SndMix();
  }

  return 0;
}
