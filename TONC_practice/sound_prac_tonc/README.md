# Adapt the gba devkitpro `basic_sound` 

- Modify the `Makefile` to:

    - include the `libtonc`

    - able to use the music data files: `soundbank.h`, `soundbank.bin` without generating them from the `.wav`or `.mod` files.

        - to use them without generating them from the `.wav` or `.mod`, both must be in the `build` folder of the project.

            - However, if we want to `make` after `make clean` (to make sure the project is generated cleanly), the music data files are deleted !

                - include them in a seperate folder which is not effected by the `make clean`, such as folder `music_data`. the following modification must be applied

                ```
                export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
					$(foreach dir,$(DATA),$(CURDIR)/$(dir)) \
					$(foreach dir,$(GRAPHICS),$(CURDIR)/$(dir)) \
					$(foreach dir,$(MUSIC),$(CURDIR)/$(dir))
                
                export INCLUDE	:=	$(foreach dir,$(INCLUDES),-iquote $(CURDIR)/$(dir)) \
					$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
					-I$(CURDIR)/$(MUSIC) \
					-I$(CURDIR)/$(BUILD)
                ```

                - if the `VPATH` is kept as original

                    ```
                    export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
                        $(foreach dir,$(DATA),$(CURDIR)/$(dir)) \
                        $(foreach dir,$(GRAPHICS),$(CURDIR)/$(dir)) \
                        $(foreach dir,$(MUSIC),$(CURDIR)/$(dir))
                    ```

                    The following error when `make` happens

                    ```
                    make[1]: *** No rule to make target 'soundbank.bin.o', needed by '/home/lantran/GBA_DEV/DELL-GBA/GBA_DEV/TONC_practice/basic_sound_prac_tonc/basic_sound_prac_tonc.elf'.  Stop.
                    make: *** [Makefile:143: build] Error 2
                    ```
                - if the `INCLUDE` is kept as original

                    ```
                    export INCLUDE	:=	$(foreach dir,$(INCLUDES),-iquote $(CURDIR)/$(dir)) \
                        $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                        -I$(CURDIR)/$(MUSIC)
                    ```

                    The following error when `make` happens

                    ```
                    /home/lantran/GBA_DEV/DELL-GBA/GBA_DEV/TONC_practice/basic_sound_prac_tonc/source/MaxModExample.c:7:10: fatal error: soundbank.h: No such file or directory
                        7 | #include "soundbank.h"
                        |          ^~~~~~~~~~~~~
                    compilation terminated.
                    make[1]: *** [/opt/devkitpro/devkitARM/base_rules:40: MaxModExample.o] Error 1
                    make: *** [Makefile:143: build] Error 2
                    ```
                
                - if the `CFLAGS += $(INCLUDE)` is put right after the line `export INCLUDE	:=	...` instead of at the orginial position, it introduces the error 

                ```
                /home/lantran/GBA_DEV/DELL-GBA/GBA_DEV/TONC_practice/basic_sound_prac_tonc/source/MaxModExample.c:2:10: fatal error: tonc.h: No such file or directory

                2 | #include <tonc.h>

                | ^~~~~~~~

                compilation terminated.

                make[1]: *** [/opt/devkitpro/devkitARM/base_rules:40: MaxModExample.o] Error 1

                make: *** [Makefile:142: build] Error 2
                ```



# The GBA Direct sound channel problem - solution

- Why even though the `mmVBlank` in this project or `SndVSync` in `TONC_practice/deku_sound_day-2-tonc` are synchronized with VBLANK interrupt but the sound generated is much slower frequency whenever the main while-loop contains heavy computations (such as `tte_printf()` for text printing from `libtonc` and the text contains fast updated computation such as in `TONC_practice/deku_sound_day-2-tonc`) compared to the referenced sound?

    - CHATGPT reply:

        Conceptually, the sequence is:

        The CPU is executing the main program.

        A VBlank interrupt occurs.

        The CPU temporarily suspends the main program.

        The CPU executes mmVBlank().

        When mmVBlank() finishes, the CPU returns to the interrupted main program.

        When the interrupt occurs:

        The interrupt handler mmVBlank() is executed.

        Once the interrupt handler finishes, execution returns to VBlankIntrWait().

        VBlankIntrWait() returns.

        The next instruction, mmFrame(), executes.

        Therefore, the code after VBlankIntrWait() executes after the VBlank interrupt handler has finished, assuming the normal interrupt handling sequence.

        In summary: mmVBlank() executes automatically in response to the VBlank interrupt. mmFrame() and the remaining code in your loop execute in the main program after VBlankIntrWait() wakes up and returns. They can still execute during the VBlank period itself.

        Yes! There is a very strong possibility that the tte_printf() commands inside your while loop are contributing to the sound stuttering or interruptions.

        The reason is related to CPU execution time, frame timing, and how Maxmod processes audio.

        The important thing is that tte_printf() is executed by the CPU
        When you execute many tte_printf() calls:

        The CPU spends time formatting text.

        It spends time writing characters to the text engine's screen memory.

        The main loop takes longer to complete.

        Other CPU-based processing may be delayed.

        Consequently, if your audio processing depends on regular calls to mmFrame(), excessive processing in the main loop can affect its timing.

        The GBA has approximately:

        16.7 ms per frame.

        1.1 ms of VBlank.

        15.6 ms of visible drawing time.

        5. One more important consideration: VBlank timing
        The GBA has approximately:

        16.7 ms per frame.

        1.1 ms of VBlank.

        15.6 ms of visible drawing time.

        Your tte_printf() calls execute after VBlankIntrWait() returns. Therefore, they are not guaranteed to execute during VBlank.

        If you perform extensive screen updates during the visible drawing period, you can also introduce display-related problems, although that is separate from audio stuttering.

        And there is an important consequence: tte_printf() can delay the next execution of mmFrame(), even though tte_printf() itself executes after the previous VBlank interrupt.

        Let's walk through exactly why.

        Suppose the first VBlank interrupt occurs at time T0.

        The execution sequence is:

        Frame N
        1. VBlank interrupt occurs

        The interrupt handler mmVBlank() executes.

        2. Interrupt handler returns

        The CPU resumes execution inside VBlankIntrWait().

        3. VBlankIntrWait() returns

        Your main program continues.

        4. mmFrame() executes

        Maxmod performs its frame-based processing.

        5. Other main-loop instructions execute

        Including key_poll(), sound-effect checks, and tte_printf().

        6. The loop reaches its end

        It calls VBlankIntrWait() again.

        7. The CPU waits for the next VBlank interrupt.

        The crucial observation is that the CPU cannot start the next iteration of your loop until it finishes the current iteration.

        2. How can tte_printf() affect the next mmFrame()?
        Consider this example:

        Suppose your main loop takes 2 ms without printing text, but takes 25 ms when printing all the information.

        The GBA frame period is approximately 16.7 ms.

        Notice something important:

        The VBlank interrupt can still occur while tte_printf() is executing.

        The interrupt handler mmVBlank() can interrupt the printing operation, execute, and then return to the printing operation.

        However, mmFrame() is not automatically executed by that interrupt.

        It must wait until the main program reaches the next mmFrame() instruction.

        This is the actual relationship between the two.

        3. Why does this affect the sound frequency?
        Here we need to distinguish two different concepts in Maxmod:

            1. Audio sample playback frequency: The rate at which the GBA sound hardware plays individual audio samples. This is controlled primarily by hardware timers and DMA.

            2. Sound sequencing and frame-based processing: The progression of music and other sound-system operations handled by Maxmod's software.

        mmFrame() is part of the second category.

        If your main loop becomes too slow, Maxmod may not receive its regular frame updates. This can affect the timing of sound events and music sequencing.

        5. The most important takeaway
        Your initial assumption was that:

        mmFrame() executes every time VBlank occurs.

        But the actual relationship is:

            1.mmVBlank() executes in response to VBlank.

            2.mmFrame() executes when the main program reaches it after VBlankIntrWait().

            3.tte_printf() executes in the main program and consumes CPU time.

            4.If tte_printf() takes too long, it can delay the next call to mmFrame().

        The interrupt does not guarantee that your main-loop instructions execute once per VBlank. Your main loop must finish its work quickly enough to maintain that relationship.
        That is why even though tte_printf() executes after the VBlank interrupt, it can still affect the timing of the next mmFrame() call.
    
    - **Conclusion**: the sound generated is not only decided by the `mmVBlank` (`SndVSync`) but the timing of `mmFrame` (`SndMix`) are also critical. `mmFrame` (`SndMix`) must be upated per frame (as mentioned as a comment for the `SndMix` in [deku_sound_day-2-tonc](../deku_sound_day-2-tonc/source/Main.c)), if the update misses any frame -> we have the consequence as reported in the quesitons. Even though `mmFrame` (`SndMix`) does not need to happend at exactly the VLBANK interrup like `mmVBlank` (`SndVSync`) (which is used to synchronize sound buffer-end, so that the DMA does not goes beyond the sound data. As mentioned in [GBATEK/GBA Sound Channel A and B - DMA Sound]). As a result, the solution is to have another timer such as `II_TIMER2` in this project, whose period is ~ a frame period (~17ms), and its interrupt routine is `mmFrame` (`SndMix`) when it overflows.

        - However, the timer does not provide the best match to the referenced sound because there is still a slight miss-match between the setup timer and the frame period (which after certain amount of frame will also causes the missing frame effect). In the same comment about `SndMix` in [deku_sound_day-2-tonc](../deku_sound_day-2-tonc/source/Main.c), the author recommends to "If you think you could get missed frames, you might want to do this in your VBlank function..". Therefore, the newest modifition in [deku_sound_day-2-tonc](../deku_sound_day-2-tonc/source/Irq_tonc.c), is to nest the function `SndMix` inside `SndVSync` (and of course, `SndVSync` is synchronized with VBLANK interrupt) -> the result is that the generated sound in [deku_sound_day-2-tonc](../deku_sound_day-2-tonc/source/Main.c) is exactly the same as the referenced even with the heavy computation tasks of `tte_printf()` in the main while-loop! 


[GBATEK/GBA Sound Channel A and B - DMA Sound]: https://problemkaputt.de/gbatek.htm#gbasoundchannelaandbdmasound 

# The GBA direct sound channel addition info

```
Sound GBA

Direc spund chammel A - Fifo A (16 bytes)
Direc spund chammel B - Fifo B (16 bytes)

DMA:
DMA channels 1 and 2 have this special sound mode, which causes them to fire up and transfer 16 bytes of data whenever the sound FIFO has played its last byte of data
Bits 12 and 13 set the DMA mode
mode 3 is sound mode
REG_DM1CNT_H = DMA_DEST_FIXED | DMA_REPEAT | DMA_WORD | DMA_MODE_FIFO | DMA_ENABLE;
 it will just keep on going forever until you stop it by unsetting the enable bit (DMAxCNT are write only, so just zero the whole reg).
! In thus case the souce address in DMA is set to inc after each transfer -> DMA could transfer data not in the sound data rabge anymore -> to tackle this:
Timer 1 to track the sample length or synchr with Vblank ( same advice in GBATEK - Sync Sample Buffer)

TIMER: 
You also need to set up a timer to tell the FIFO how often to play a sample. The FIFO plays a sample every time the timer overflows.

SETUP SOUND CHANNEL - link to timer 


GBATEK: 
Sound DMA (FIFO Timing Mode) (DMA1 and DMA2 only)
In this mode, the DMA Repeat bit must be set, and the destination address must be FIFO_A (040000A0h) or FIFO_B (040000A4h).
Upon DMA request from sound controller, 4 units of 32bits (16 bytes) are transferred (both Word Count register and DMA Transfer Type bit are ignored). The destination address will not be incremented in FIFO mode.
Keep in mind that DMA channels of higher priority may offhold sound DMA. For example, when using a 64 kHz sample rate, 16 bytes of sound DMA data are requested each 0.25ms (4 kHz), at this time another 16 bytes are still in the FIFO so that there's still 0.25ms time to satisfy the DMA request. Thus DMAs with higher priority should not be operated for longer than 0.25ms. (This problem does not arise for HBlank transfers as HBlank time is limited to 16.212us.)

(gemini ai)
What "reset FIFO" actually does
Direct Sound Channel A has a small hardware queue (FIFO A) that holds queued PCM samples waiting for the sound timer to clock them out. Writing 1 to the FIFO A reset bit discards any leftover, unplayed bytes currently sitting in that queue so you start with a clean slate (it acts as a one-shot trigger/clear, not a latch you leave on).
Watch out for leaving the bit set or resetting mid-stream: If you trigger a FIFO reset while DMA1 is actively running without coordinating your buffer swap, you throw away samples that were already fetched from memory—creating a gap/skip in playback.

Cowbite spec
To fill them using DMA, first set Timer 0 or Timer 1 to refresh at the appropriate sample rate (for example, 16khz). Next, set the DMA source address to a sound sample in memory, and the destination address to one of these FIFO registers. Use REG_SOUNTCNT_H to reset FIFO and tell Direct Sound to get its sampling rate from Timer 0 or Timer 1. Finally, set the DMA control register to start on FIFO empty (start mode 11) and to repeat, then enable the timers. All of this will cause the hardware to play sound samples in FIFO at the rate specified in your timer, and automatically refill them using DMA.

Gemini ai
is the dma tied to the fifo responsible to reset the fifo sound?
No—the DMA channel (DMA1 or DMA2) is not responsible for resetting the sound FIFO.
	•	Who resets it: Your CPU code, by setting the FIFO reset bit in SOUNDCNT_H (4000082h: bit 11 for FIFO A, bit 15 for FIFO B).
	•	What DMA actually does: It only reacts to the FIFO’s refill requests (pushing words into REG_SGFIFOA / REG_SGFIFOB). It has no hardware mechanism to flush or clear the FIFO.
	•	What stays on you: Resetting the FIFO does not rewind DMA1SAD or clear DMA1CNT_H; stopping, re-pointing, or re-enabling the transfer is still managed by your code.

The CPU resets the sound FIFO only when your code explicitly writes 1 to the reset bit in SOUNDCNT_H (4000082h: bit 11 for FIFO A, bit 15 for FIFO B)—it never happens automatically on a timer tick, a DMA refill, or a VBlank interrupt.
In practice, you trigger that write at a few specific moments:
	•	During sound/mixer initialization: Right before starting playback so you don't inherit leftover bytes from before your routine ran.
	•	When stopping or tearing down a channel: To clear stale queued samples when shutting off a sound or switching audio modes.
	•	On a hard stream/buffer resync: For example, when changing sample formats/rates or recovering after an intentional stop-and-restart of DMA1 (like the tutorial's REG_DM1CNT_H = 0 → reload REG_DM1SAD → re-enable sequence).
	•	During a pause/seek/track swap (if you accept a brief pop): Some simple engines reset the FIFO when switching tracks so the old tail doesn't bleed in, though double-buffered mixers usually avoid doing it mid-stream to prevent clicks.
One subtle register-write gotcha
Because SOUNDCNT_H is a writable control register, if you keep SOUNDA_FIFORESET / SOUNDB_FIFORESET OR'd into a cached value and rewrite REG_SOUNDCNT_H during your frame/audio update, you'll keep re-triggering the reset—so treat it as a deliberate, one-off flag rather than part of your steady-state mask.

One subtle register-write gotcha
Because SOUNDCNT_H is a writable control register, if you keep SOUNDA_FIFORESET / SOUNDB_FIFORESET OR'd into a cached value and rewrite REG_SOUNDCNT_H during your frame/audio update, you'll keep re-triggering the reset—so treat it as a deliberate, one-off flag rather than part of your steady-state mask. 
what do you mean? Does it mean even i do not write to the fifo reset but but another bit, it will trigger the fifi reset again ?
No—writing to another bit alone does not trigger a FIFO reset. What triggers the reset is the bit value actually written into SOUNDCNT_H on that specific write (bit 11 = 1 for FIFO A, bit 15 = 1 for FIFO B).
Why the "cached value" gotcha happens
On the GBA, REG_SOUNDCNT_H is a 16-bit write-mostly/control register, not a set of toggleable latches you "turn on and leave on." Your CPU always writes a full 16-bit value.
	•	Safe rewrite (changing volume, routing, or timer): If you write 0x0600 (bit 11 is 0), you change the other settings and do not reset FIFO A.
	•	Accidental re-trigger (cached mask bug): Suppose in your init code you did:

u16 soundMask = SOUNDA_VOLUME_100 | SOUNDA_LOUT | SOUNDA_ROUT | SOUNDA_FIFORESET;
REG_SOUNDCNT_H = soundMask; // resets FIFO A once

	•	If you later reuse soundMask—or soundMask | SOUNDA_TIMER_1—to update another field in REG_SOUNDCNT_H, bit 11 is still 1 in the value you write, so the hardware sees another reset request and flushes FIFO A again.
Practical rule
Keep SOUNDA_FIFORESET / SOUNDB_FIFORESET out of any persistent state variable. Mask it out when saving/updating your steady-state config (soundMask &= ~SOUNDA_FIFORESET;), and only OR it into the temporary value passed to REG_SOUNDCNT_H at the exact moment you want a flush.

In case that fifo reset only done once at the beginning to start with a clean sound, but during the sound playback, dma1 or 2 is set to mode 11 where it starts with an empty fifo then what is the effect on the generated sound?

Starting with an empty FIFO after a one-time reset has no ongoing negative effect on playback—in DMA mode 11(Special/FIFO mode), an empty FIFO is the normal trigger that tells DMA1/2 to refill it.
What you actually hear
	•	Normal playback (most likely): Right after the initial reset and DMA enable, DMA1/2 immediately bursts its 4-word (16-byte) refill into the FIFO. The sound timer then clocks samples out smoothly with no extra clicks, gaps, or resets.
	•	Startup pop or micro-dropout (edge case): You only hear a brief click or silent tick at the very start if the sound timer is already ticking before DMA1/2 is enabled, or if bus contention delays the first refill long enough for the FIFO to stay empty for a sample period.
	•	No recurring distortion: Because the reset bit is no longer being written, the FIFO is not being flushed again mid-stream; after the initial fill, DMA simply tops it back up whenever it drains to the refill threshold.


Chatgpt

Try: 
static int frameCounter = 0;

frameCounter++;

if (frameCounter >= 10)
{
    frameCounter = 0;

    tte_printf("#{P:0,32}");
    tte_printf("C0.data:");
    tte_printf("#{P:64,32}");
    tte_printf(htoa((s32)sndChannel[0].data));
}

Try:

while (1)
{
    VBlankIntrWait();

    // Generate the next audio buffer first
    SndMix();

    key_poll();

    // Handle input
    // ...

    // Print information
    // ...
}
```
