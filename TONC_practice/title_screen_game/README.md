# Title screen


# Edit the .xcf to png

- Make different png share the same indexed- color palette
    
    - https://www.lifewire.com/generate-a-color-scheme-from-image-1701671

# Importing the title screen as tile-map ?

- Using MODE 0: to have as many layers as possible

- NOT POSSIBLE -> number of tiles / layer ~ 600 TILE8 [see title-screen_0.h](./include/title-screen_0.h) or [see title-screen_sky_1.h](./include/title-screen_sky_1.h); and we have 2 layers ~1200 TILE8 => IMPOSSOBLE TO FIT IN THE VRAM, which is shared with many other functions. 

# Importing the title screen as bitmap ?

- POSSIBLE, BUT STATIC -> current approach.

- The code is based on the [tonc example - basic - pageflip].

- [Tonc-Chapter 5 The bitmap mode] 

    - Usually it’s not actually the width (i.e., the number of pixels in a row) that’s important, but the pitch. The pitch is defined as the number of bytes in a scanline

    - 8bpp images the pitch and width the same. 16bpp images (2 bytes per pixel) the pitch is the width times two

    - memory alignment: This is why scanlines in some bitmap file formats are always aligned to 32-bit boundaries.


[Tonc-Chapter 5 The bitmap mode]: https://gbadev.net/tonc/bitmaps.html
[tonc example - basic - pageflip]: https://github.com/gbadev-org/libtonc-examples/tree/master/basic/pageflip