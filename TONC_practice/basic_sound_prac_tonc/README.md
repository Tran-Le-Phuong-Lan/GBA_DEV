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



