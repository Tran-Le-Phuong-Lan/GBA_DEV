// #include <gba.h>
#include <tonc.h>
#include <maxmod.h>

#include <stdio.h>

#include "soundbank.h"
#include "soundbank_bin.h"
#include "tonc_input.h"


// combine mmVBlank and mmFrame
void sound_funcs ()
{
	mmVBlank();

	mmFrame();
}

IWRAM_CODE void isr_master();

typedef enum GAME_STATE {
	START,
	END
} GAME_STATE;

int main() {

	GAME_STATE game_state = START;

	// Init interrupts and VBlank irq.
  	irq_init(isr_master);
	// irq_add(II_VBLANK, mmVBlank);
	// irq_add(II_TIMER2, mmFrame);
	irq_add(II_VBLANK, sound_funcs);


	// initialize BG for printing text
	REG_DISPCNT= DCNT_MODE0 | DCNT_BG0;

	// Init BG 0 for text on screen entries.
	tte_init_se_default(0, BG_CBB(0)|BG_SBB(31));
	// Enable TTE's console functionality
	tte_init_con();


	// initialise maxmod with soundbank and 8 channels
    mmInitDefault( (mm_addr)soundbank_bin, 8 );

	// Start playing module
	mmStart( MOD_CARCASSONNE, MM_PLAY_LOOP );

	mm_sound_effect sfx_cur = {
		{ SFX_MEEBLE } ,			// id
		(int)(1.0f * (1<<10)),	// rate
		0,		// handle
		255,	// volume
		0,		// panning
	};

	mm_sound_effect sfx_meep = {
		{ SFX_ERROR } ,			// id
		(int)(1.0f * (1<<10)),	// rate
		0,		// handle
		255,	// volume
		255,	// panning
	};

	// print the instructions
	tte_printf("#{P:0,0}");        // Goto (0, 0)
	tte_printf("MaxMod Audio demo");   // Print "Hello world!"
	tte_printf("#{P:0,8}");        
	tte_printf("Hold A for sfx_cur sound"); 
	tte_printf("#{P:0,16}");        
	tte_printf("Press B for sfx_meep sound");
	
	// sound effect handle (for cancelling it later)
	mm_sfxhand amb = 0;

	// setup the timer 2 for mmFrame
	// ~ 17ms (using the python file `TONC_practice/calculation.ipynb` to calculate)
	// REG_TM2D= 65257;

	do {

		// int keys_pressed, keys_released;
		
		VBlankIntrWait();
		// mmFrame();
		// if (game_state == START)
		// {
		// 	REG_TM2CNT= TM_FREQ_1024|TM_IRQ|TM_ENABLE ;
		// 	game_state = END;
		// }
	
		// scanKeys();
		key_poll();

		// keys_pressed = keysDown();
		// keys_released = keysUp();

		// Play looping sfx_cur sound effect out of left speaker if A button is pressed
		// if ( keys_pressed & KEY_A ) 
		// if ( key_hit(KEY_A) ) 
		if ( key_hit(KEY_A) ) 
		{
			amb = mmEffectEx(&sfx_cur);
			// mmEffectEx(&sfx_cur);
		}

		// // stop sfx_cur sound when A button is released
		// if ( keys_released & KEY_A ) 
		if ( key_released(KEY_A) ) 
		{
			mmEffectCancel(amb);
		}

		// Play explosion sound effect out of right speaker if B button is pressed
		// if ( keys_pressed & KEY_B ) 
		if ( key_hit(KEY_B) ) 
		{
			mmEffectEx(&sfx_meep);
		}

			// Print out some info on the screen
		tte_printf("#{P:0,32}");
		tte_printf("C0.data:");
		tte_printf("#{P:64,32}");
		// tte_printf(htoa((s32)sndChannel[0].data));
		tte_printf("#{P:0,40}");
		tte_printf("C0.pos:");
		tte_printf("#{P:64,40}");
		// tte_printf(htoa((s32)sndChannel[0].pos));
		tte_printf("#{P:0,48}");
		tte_printf("C0.inc:");
		tte_printf("#{P:64,48}");
		// tte_printf(htoa((s32)sndChannel[0].inc));
		tte_printf("#{P:0,58}");
		tte_printf("C0.vol:");
		tte_printf("#{P:64,56}");
		// tte_printf(htoa((s32)sndChannel[0].vol));
		tte_printf("#{P:0,64}");
		tte_printf("C0.len:");
		tte_printf("#{P:64,64}");
		// tte_printf(htoa((s32)sndChannel[0].length));
		tte_printf("#{P:0,72}");
		tte_printf("C0.len:");
		tte_printf("#{P:64,72}");
		// tte_printf(htoa((s32)sndChannel[0].loopLength));

		tte_printf("#{P:0,88}");
		tte_printf("C1.data:");
		tte_printf("#{P:64,88}");
		// tte_printf(htoa((s32)sndChannel[1].data));
		tte_printf("#{P:0,96}");
		tte_printf("C1.data:");
		tte_printf("#{P:64,96}");
		// tte_printf(htoa((s32)sndChannel[1].pos));
		tte_printf("#{P:0,104}");
		tte_printf("C1.inc:");
		tte_printf("#{P:64,104}");
		// tte_printf(htoa((s32)sndChannel[1].inc));
		tte_printf("#{P:0,112}");
		tte_printf("C1.inc:");
		tte_printf("#{P:64,112}");
		// tte_printf(htoa((s32)sndChannel[1].vol));
		tte_printf("#{P:0,120}");
		tte_printf("C1.inc:");
		tte_printf("#{P:64,120}");
		// tte_printf(htoa((s32)sndChannel[1].length));
		tte_printf("#{P:0,128}");
		tte_printf("C1.loop:");
		tte_printf("#{P:64,128}");
		// tte_printf(htoa((s32)sndChannel[1].loopLength));

	} while( 1 );
}
