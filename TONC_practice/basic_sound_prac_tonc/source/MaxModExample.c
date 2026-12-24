// #include <gba.h>
#include <tonc.h>
#include <maxmod.h>

#include <stdio.h>

#include "soundbank.h"
#include "soundbank_bin.h"

IWRAM_CODE void isr_master();

int main() {

	// irqInit();

	// // Maxmod requires the vblank interrupt to reset sound DMA.
	// // Link the VBlank interrupt to mmVBlank, and enable it. 
	// irqSet( IRQ_VBLANK, mmVBlank );
	// irqEnable(IRQ_VBLANK);

	// consoleDemoInit();

	// Init interrupts and VBlank irq.
  	irq_init(isr_master);
	irq_add(II_VBLANK, mmVBlank);

	// initialize BG for printing text
	REG_DISPCNT= DCNT_MODE0 | DCNT_BG0;

	// Init BG 0 for text on screen entries.
	tte_init_se_default(0, BG_CBB(0)|BG_SBB(31));
	// Enable TTE's console functionality
	tte_init_con();

	// // ansi escape sequence to clear screen and home cursor
	// // /x1b[line;columnH
	// iprintf("\x1b[2J");

	// initialise maxmod with soundbank and 8 channels
    mmInitDefault( (mm_addr)soundbank_bin, 8 );

	// Start playing module
	// mmStart( MOD_PIANO, MM_PLAY_LOOP );

	mm_sound_effect sfx_cur = {
		{ SFX_CURSOR } ,			// id
		(int)(1.0f * (1<<10)),	// rate
		0,		// handle
		255,	// volume
		0,		// panning
	};

	mm_sound_effect sfx_meep = {
		{ SFX_MEEBLE } ,			// id
		(int)(1.0f * (1<<10)),	// rate
		0,		// handle
		255,	// volume
		255,	// panning
	};

	// // ansi escape sequence to clear screen and home cursor
	// // /x1b[line;columnH
	// iprintf("\x1b[2J");

	// // ansi escape sequence to set print co-ordinates
	// // /x1b[line;columnH
	// iprintf("\x1b[0;8HMaxMod Audio demo");
	// iprintf("\x1b[3;0HHold A for sfx_cur sound");
	// iprintf("\x1b[4;0HPress B for sfx_meep sound");

	// print the instructions
	tte_printf("#{P:0,0}");        // Goto (0, 0)
	tte_printf("MaxMod Audio demo");   // Print "Hello world!"
	tte_printf("#{P:0,8}");        
	tte_printf("Press A for sfx_cur sound"); 
	tte_printf("#{P:0,16}");        
	tte_printf("Press B for sfx_meep sound");
	
	// sound effect handle (for cancelling it later)
	// mm_sfxhand amb = 0;

	do {

		// int keys_pressed, keys_released;
		
		VBlankIntrWait();
		mmFrame();
	 
		// scanKeys();
		key_poll();

		// keys_pressed = keysDown();
		// keys_released = keysUp();

		// Play looping sfx_cur sound effect out of left speaker if A button is pressed
		// if ( keys_pressed & KEY_A ) 
		if ( key_hit(KEY_A) ) 
		{
			// amb = mmEffectEx(&sfx_cur);
			mmEffectEx(&sfx_cur);
		}

		// // stop sfx_cur sound when A button is released
		// if ( keys_released & KEY_A ) 
		// {
		// 	mmEffectCancel(amb);
		// }

		// Play explosion sound effect out of right speaker if B button is pressed
		// if ( keys_pressed & KEY_B ) 
		if ( key_hit(KEY_B) ) 
		{
			mmEffectEx(&sfx_meep);
		}

	} while( 1 );
}
