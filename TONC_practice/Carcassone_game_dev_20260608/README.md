# Convention

- The technical term for programming graphic in GBA system is tile (the same as in TONC document). The carcassonne game tile is called `tiles_gbcMap_v2` as in [tiles-walllite.s](./source/tiles-walllite.s) or game tile map or 9-tile map.

- The graphical tile idx order on a carcassonne game tile

```
0 1 2
3 4 5
6 7 8
```

# Game Background, and cursor

- Mode 1: bg 0 - reg, bg 1 - reg, bg 2 - aff, bg 3 - not used

- bg2 -aff = carcassonne game background, linear map layout (using array row*w + col for addressing SE), 256 color pallete only

    - **SE of aff bg is only 8 bit, which is called SAE (screen affine entry, in TONC). SE, in TONC and in this context, is screen entry of regular background** ! instead of 16-bit SE in case of reg bg

    - each **tile in aff bg** is **8x8p@8bpp = DTILE** instead of STILE (8x8p@4bpp)

    - **SE is in VRAM**, which only allows **16-/32-bit write** => each time, we have to **write 2/4 DTILEs at once, DTILE = SAE (screen affine entry).**

    - **on the screen**, we are seeing **SAE tiles** !. The step of **converting pixel unit into Tile unit = converting pixel unit into SAE tile unit**. Because we can not write to VRAM in 8-bit, we need to write to SAE through SE. Therefore, we need to **convert SAE index to SE index in order to use `pse`** (`SCR_ENTRY *bg0_map= se_mem[SBB_0]; SCR_ENTRY *pse= bg0_map;`). see the code below (extracted from the `./source/draw_tile_demo.c`) 

    ```
    SCR_ENTRY *pse= bg0_map;
    u16 obj_x_coord, obj_y_coord; // in unit [pixel]
    u32 se_curr;
    u32 sae_curr;
    ...
    // calculate the Se_index, map size 32x32t
    // >> 3: divided by 8 to convert to unit [tile]
    //							 32 = width of the map size in unit [tile]	
    sae_curr = (obj_y_coord >> 3)*32 + (obj_x_coord >>3);
    se_curr = sae_curr >> 1;
    ```

    - Because each time we adress 2 adjacent SAEs at once, in order to write to a specific SAE among the two, the code below (extracted from the `./source/draw_tile_demo.c`) is the solution

    ```
        if (sae_curr % 2 == 0)
    {
        // write to lower 8-bit of pse, preseve the higher 8-bit of pse
        pse[se_idx] = (pse[se_idx] & 0xFF00) | ((cas_tile_map_id[rand_cat][0*3 + 0]+1) & 0x00FF);
    }
    else
    {
        // write higer 8-bit of pse, preserve the lower 8 bit of pse
        pse[se_idx] = (pse[se_idx] & 0x00FF) | (((cas_tile_map_id[rand_cat][0*3 + 0]+1)<<8)  & 0xFF00);
    }
    ``` 

- From [GBATEK](https://problemkaputt.de/gbatek.htm#lcdcolorpalettes), 

> Note that some OBJs may access palette RAM in 16 color mode, while other OBJs may use 256 color mode at the same time. Same for BG0-BG3 layers.

- FRom TONC - `tonc_memdef.h`, the **7th bit (Color mode (16/16 or 256/1)) in REG_BGxCNT has no effect when the BG is AFF**.

>#define BG_4BPP				 0	//!< 4bpp (16 color) bg (no effect on affine bg)
>
>#define BG_8BPP			0x0080	//!< 8bpp (256 color) bg (no effect on affine bg)

- The **data tile is 8x8p@8bpp for bg**, which is **reused for sprite cursor in this context**. **Therefore**, the **sprite** object **must be 8x8p@8bpp** as well

- `grit` can be used as independent program, enter `grit` in terminal to check its existence.

    - Example of using `grit` independently:

        - `cd` into the a folder such as `graphic_process`, in this case

        - prepare the `.png` source file and the `.grit` file contains all the `grit` optional flags in `graphic_process` folder 

        - Inside the folder `graphic_process`: `grit tiles-gbc-v2.png -fts -ff tiles-gbc-v2.grit`

- in this context, tile = 8x8p. GBA screen size = X_Width x Y_Height = 30 x 20 tiles. This could be check by:
    
    1. open a game ROM in NO$GGBA: such as tonc-example `brin_demo` -> open the BG view map, count the tiles.
    
    2. looking at the tonc-example `sbb_reg`:

```
		bg0_pt.x += key_tri_horz(); // unit [pixel]
		bg0_pt.y += key_tri_vert();

		// Testing bg_se_id()
		// If all goes well the cross should be around the center of
		// the screen at all times.
		tx= ((bg0_pt.x>>3)+CROSS_TX) & 0x3F; // unit [tile], because bg0_pt.x>>3 = bg0_pt.x [pixel] / 8 [pixel/ tile] = [tile] 
                                             // Therefore, the  CROSS_TX and CROSS_TY are also in unit [tile].
                                             // The author wants to cross to always be in the middle, so CROSS_TX = screen width in unit tile /2 => screen X_Width = 30 [tile]; similarly the CROSS_TY = screen height in unit tile /2 => screen Y_Height = 20 [tile]
		ty= ((bg0_pt.y>>3)+CROSS_TY) & 0x3F;
```

- BG2 in mode 1 - aff bg, according to GBATEK:

    - for rolling, BG2 has 4 registers: 

```
4000028h - BG2X_L - BG2 Reference Point X-Coordinate, lower 16 bit (W)
400002Ah - BG2X_H - BG2 Reference Point X-Coordinate, upper 12 bit (W)
400002Ch - BG2Y_L - BG2 Reference Point Y-Coordinate, lower 16 bit (W)
400002Eh - BG2Y_H - BG2 Reference Point Y-Coordinate, upper 12 bit (W)

  Bit   Expl.
  0-7   Fractional portion (8 bits)
  8-26  Integer portion    (19 bits)
  27    Sign               (1 bit)
  28-31 Not used

Because values are shifted left by eight, fractional portions may be specified in steps of 1/256 pixels (this would be relevant only if the screen is actually rotated or scaled). Normal signed 32bit values may be written to above registers (the most significant bits will be ignored and the value will be cut-down to 28bits, but this is no actual problem because signed values have set all MSBs to the same value).
```
- with practice in `./source/draw_tile_demo.c`, **in simple case**, we do **not roate/scale the bg**, so the **bit 8-26 integer potion of the `REG_BGX` and `REG_BG_Y` =** value in **pixel unit** movement.

    - **IMPORTANT**: the inital position of the sprite is relative to the screen position, because when the screen is moved, the sprite is also moved the same distance refering to the map/text/static graphic background.

    - default reference **point (0,0) of the map/ screen is upper left pixel**, **right = positive x** direction, **down = positive y** direction

```
BG_AFFINE bgaff;
//-- tonc_types.h
//! Affine parameters for backgrounds; range : 0400:0020 - 0400:003F
typedef struct AFF_DST_EX BG_AFFINE;
typedef struct AFF_DST_EX
{
	s16 pa, pb;
	s16 pc, pd;
	s32 dx, dy;
} ALIGN4 AFF_DST_EX, BgAffineDest;
.....
bgaff= bg_aff_default;
//-- tonc_core.c
const BG_AFFINE bg_aff_default= { 256, 0, 0, 256, 0, 0 };
....
AFF_SRC_EX asx=
{
    32<<8, 64<<8,			// Map coords.
    120, 80,				// Screen coords.
    0x0100, 0x0100, 0		// Scales and angle.
};

// dir + A : move map in screen coords
if(key_is_down(KEY_A))
{
    asx.scr_x += key_tri_horz();
    asx.scr_y += key_tri_vert();
}
else	// dir : move map in map coords
{
    asx.tex_x -= DX*key_tri_horz();
    asx.tex_y -= DX*key_tri_vert();
}

bg_rotscale_ex(&bgaff, &asx);
REG_BG_AFFINE[2]= bgaff;

//-- tonc_types.h
typedef struct AFF_SRC_EX
{
	s32 tex_x;	//!< Texture-space anchor, x coordinate	(.8f)
	s32 tex_y;	//!< Texture-space anchor, y coordinate	(.8f)
	s16 scr_x;	//!< Screen-space anchor, x coordinate	(.0f)
	s16 scr_y;	//!< Screen-space anchor, y coordinate	(.0f)
	s16 sx;		//!< Horizontal zoom	(8.8f)
	s16 sy;		//!< Vertical zoom		(8.8f)
	u16 alpha;	//!< Counter-clockwise angle ( range [0, 0xFFFF] )
} ALIGN4 AFF_SRC_EX, BgAffineSource;

//-- tonc_memmap.h
//! \name Affine background parameters. (write only!)
#define REG_BG_AFFINE		((BG_AFFINE*)(REG_BASE+0x0000))	//!< Bg affine array

//-- tonc_video.h
void bg_rotscale_ex(BG_AFFINE *bgaff, const AFF_SRC_EX *asx);

//-- tonc_legacy.h 
#define bga_rs_ex				bg_rotscale_ex

//-- tonc_bg_affine.c
void bg_rotscale_ex(BG_AFFINE *bgaff, const AFF_SRC_EX *asx)
{
	int sx= asx->sx, sy= asx->sy;
	int sina= lu_sin(asx->alpha), cosa= lu_cos(asx->alpha);

	FIXED pa, pb, pc, pd;
	pa=  sx*cosa>>12;	pb=-sx*sina>>12;	// .8f
	pc=  sy*sina>>12;	pd= sy*cosa>>12;	// .8f
	
	bgaff->pa= pa;	bgaff->pb= pb;
	bgaff->pc= pc;	bgaff->pd= pd;

	bgaff->dx= asx->tex_x - (pa*asx->scr_x + pb*asx->scr_y); // scr_x = dx = REG_BGX ?
	bgaff->dy= asx->tex_y - (pc*asx->scr_x + pd*asx->scr_y); // scr_y = dy = REG_BGY ?
}
     
```

- Try to modify global variable (outside of the `while(1)` -main game loop) causes corrupted data somewhere -> make the whole rom fails !

- First text system introduction in TONC is chapter **Regular tiled Background** - **Bonus demo: text** - file `/home/tlplan/GBA_DEV_REF/libtonc-examples/basic/hello/source/hello.c` + chapter **Affine Background** - file `/home/tlplan/GBA_DEV_REF/libtonc-examples/ext/sbb_aff/source/sbb_aff.c`. More details is in **Advanced - Text systems & text engine**.

```
// /home/tlplan/GBA_DEV_REF/TONC_tutorial/TONC_tutorial/tonc-code/code/tonclib/include/tonc_tte.h
#define tte_init_chr4c_default(bgnr, bgcnt)								\
	tte_init_chr4c(bgnr, bgcnt, 0xF000, 0x0201, CLR_ORANGE<<16|CLR_YELLOW,	\
		&vwf_default, NULL)

#define tte_init_chr4c_b4_default(bgnr, bgcnt)							\
	tte_init_chr4c(bgnr, bgcnt, 0xF000, 0x0201, CLR_ORANGE<<16|CLR_YELLOW,	\
		&verdana9_b4Font, chr4c_drawg_b4cts)

// /home/tlplan/GBA_DEV_REF/TONC_tutorial/TONC_tutorial/tonc-code/code/tonclib/src/tte/tte_init_chr4c.c
void tte_init_chr4c(int bgnr, u16 bgcnt, u16 se0, u32 cattrs, u32 clrs, 
	const TFont *font, fnDrawg proc)
{
    // ...
    // ...
    REG_BGCNT[bgnr]= bgcnt; // bgnr = which BG is used for text
                            // bgcnt = how the REG_BGCNT of that BG is set
}
```

- window effect

```
// /home/tlplan/GBA_DEV_REF/libtonc-examples/ext/sbb_aff/source/sbb_aff.c
void win_textbox(int bgnr, int left, int top, int right, int bottom, int bldy)
{
	REG_WIN0H= left<<8 | right;
	REG_WIN0V=  top<<8 | bottom;
	REG_WIN0CNT= WIN_ALL | WIN_BLD;
	REG_WINOUTCNT= WIN_ALL;

	REG_BLDCNT= (BLD_ALL&~BIT(bgnr)) | BLD_BLACK;
	REG_BLDY= bldy;

	REG_DISPCNT |= DCNT_WIN0;

	tte_set_margins(left, top, right, bottom);
}

// /home/tlplan/GBA_DEV_REF/TONC_tutorial/TONC_tutorial/tonc-code/code/tonclib/include/tonc_memdef.h
// --- REG_BLDY ---

//! \name Fade levels

#define BLDY_MASK		0x001F
#define BLDY_SHIFT		 0
#define BLDY(n)		((n)<<BLD_EY_SHIFT)

#define BLDY_BUILD(ey)				\
	( (ey)&31 )
```

- **PROBLEM**: the meeple must be on another bg from the bg 2 used for the whole map. BUT the biggest size regular/text background can have is 512x512 [pixel], so we have the change the bg 2 size to 512 x 512 [pixel] => with this 512 x 512 pixel aff bg, the map is too small for the game.

    - **To solve the problem**: we need to allow bg wrapping + real time rendering.

    - Assume a conceptual ctile (i.e Carcassonne tile = 3x3 tile) map : width = height = 41 ctile. The position of the 0th ctile @ relatively on the middle of the screen and the screen is relatively on the middle of the bg map = the 21th ctile (on both axes) of the conceptual ctile map. This 21th ctile is used as reference:

        1. Bg rolls every +/-3 tiles in dx =  move +/- 1 ctile in dx, refered to the 21th ctile

        2. Bg rolls every +/- 3 tiles in dy = move +/- 1 ctile in dy, refered to the 21th ctile

        3. based on 1. and 2., a function to map tile dx/dy to ctile dx/dy: to save the dynamic drawn map. the ctile map is saved as 1D array access with (ctile dy)*ctile_map_width + (ctile_dx). The ctile map is stored in array 41x41 u32.

        4. based on 1. and 2., a function to map ctile to tile: for rendering when the bg rolls.

# Feature tracking

- To track all strees, cities, fields created during the games

<a id="feature-end-open-flgs"></a>

- at the current carcassonne tile, the information of how many street / city nodes and their corresponding open/closed direction is stored in `amount_type_features_percatile` - `feature_end_open_flgs`.

    - The information in both `amount_type_features_percatile` - `feature_end_open_flgs` are kept until the game phase is changed to another `GET_TILE`. Both share the same concept `city_idx = 0, str_idx= 1;`

    - `amount_type_features_percatile` is 1D array of size 2, each element shows how many streets/cities on the current cacarssonne tile. This array is calculated based on `feature_end_open_flgs` by the func `report_amount_features_per_cartilemap`

    -  `feature_end_open_flgs` is 1D array whose data is organized as if 2D. with `feature_end_open_flgs_width = 10;`

    ```
        @ line 3125 in file `./source/draw_tile_demo.c`
        // 0xffff = no info
		// 0xTRBL; 1=end, 0=open
		// for example, 0x0000 = all sides are open; 0x1010= only T and B are open
		// feature_end_open_flgs is 2D array, index as row*width+col
		// feature_end_open_flgs[0][10] = feature_end_open_flgs[0*feature_end_open_flgs_width + i] (i=0..9) : CITY
            // BUT in the game context, only the first 4 of 10, contains meaning full information
		// feature_end_open_flgs[1][10] = feature_end_open_flgs[0*feature_end_open_flgs_width + i] (i=0..9) : STREET
            // BUT in the game context, only the first 4 of 10, contains meaning full information
		// feature_flgs_size = number feature type (i.e CITY, STREET) * feature_end_open_flgs_width
    ```

- To implement the feature tracking (street, city, church, field) in carcassonne games:

    - Solution: 
    
    **Structure:** 
    
    a feature (city, street, field) tree-like data structure. Each node has ID = SE id; parent: top link, bot link, right link, left link; child: top/bot/right/left link. There are two special node: Start node (pointing to the root node of the whole feature), End node (indicating the end of the feature in a certain direction).

    **Actions:** 

    - **Commond rules**

        1. time chronical respect: later added node into an existing structure must be child of other existent nodes in the structure.
        
    1. create the new node: initialize all of the child links to NULL, **except:** if that direction is END (i.e feature can not expand in that direction) then the child link to the END direction is initiated to END node.

    2. insert the new node: into the feature structure based on the adjacent position to the exisitng nodes, for example whether the new node is adjacent to top/ right/ bot/ left of any exisiting node, then the exsisitng node child link in that direction points to the new node.

    3. Finish linking: Link appropriate child links of other existent nodes in the structure to the added new node.

    4. Merging algorithm: an existent feature structure is used as reference - called structure ref, another existent structure- called structure 2- will be rebuilt to be integrated into the reference structure. The procedure: during the traversing of structure 2 (must be along the child link), at leaf node of structure 2, check whether it could be linked (i.e merged) to the reference structure. If yes, the leaf node from structure 2 is linked as a new child node into the appropriate position in structure ref, and being cut from from structure 2. If no, the algorithm recurse back to the leaf parent, and the same merge check applied to the leaf parent node. If this leaf parent node is linked as a child to the sturcture ref and being cut off from structure 2, all of its children also become childrens of the structure reference. Therfore the if the structure 2 is mergeable with structure ref, with this merge algorithm, the structure 2 is integrated into the structure reference with all of the nodes in the final merge structure respecting the commond rules.   

    5. Checking the finishing state of the exisitng feature. the direction with END node or with exisiting parent link is finished. if all direction top/right/bot/left of the feature is finished, then the feature is complete.

    6. Only for Street and City: a node in a city- or street- feature structure represents one carcassonne game tile (i.e 9-tile map in the code context). If on a carcassonne game tile has 1 city open to top and/or bottom and/or left and/or right, then a node opening to corresponding opening directions is created, its location (i.e coordinate) is the carcassonne game tile location (i.e the conceptual 2D coordinate x & y map for the game, in the section **Game Background, and cursor** above). If on a carcassone game tile has 2 independents cities, then two independent nodes with the same location are created, and because of the carcassonne game design, the two node will have the opposite opening directions. **The city/ street node DOES have the infomation of graphical game tile IDs (the ID defined in [`tiles_gbcMap_v2`](./source/carcas_data.s)), of which it is made.**

- **tile data feature**

| [TID in VRAM][link] - type    | END DIR (x = no end in all direction)|
| --------              | -------               |
| 14 - city             | x                     |
| 15 - city             | right/ bot **(a)**               |
| 16 - city             | bot/ left  **(b)**              |
| 17 - city             | top/ left **(c)**                |
| 18 - city             | top/ right **(d)**              |
| 19 - city             | right/ bot  **(a)**             |
| 20 - city             | bot/ left   **(b)**           |
| 21 - city             | right/ bot  **(a)**            |
| 22 - city             | bot/ left   **(b)**           |
| 23 - city             | x               |
| 24 - city             | if linked through child  right/ bot -> right/ bot  **(a)**// if linked through child top/ left-> top/ left **(c)**             |
| 25 - city             | if linked through child bot/ left-> bot/ left **(b)**// if linked through child top/ right-> top/ right **(d)**|

[link]: ./source/tiles-walllite.h 

# Point Counts

- **IMPORTANT**: (by default) bg1 top left corner = screen top left corner (while bg2 due to the game development, it has been rolled to another position). **Regular background SE is always 16-bit, whether reg background is 4bpp/ 8pp**.

    - The bg1 is already implemented as BG 1, regular, 8bpp. The bg1 is already rolled to the same initial position as bg2 affine. The bg1 has tile set defined in [`tiles-bg1.h`](./source/tiles-bg1.h) and[`tiles-bg1.s`](./source/tiles-bg1.s).

    - The bg1 shares the already loaded palette of bg2.

    - The bg1 at the moment is used for indicating each field area existing on the carcassone game.

- To display a field

    - use 2 arrays

        - `carcassonne_full_map_layer1`: each element to contain the game tile location (`.car_map_coord`) and its index (`.car_tid`) into the corresponding field graphic stored in `carcassonne_full_map_layer1_graphic`

        - `carcassonne_full_map_layer1_graphic`: each element to store the graphical tile by tile (9 tiles) of the game tiles constituting the current field.

- **Counting points of finish cities within a field**
    
    Solution: there is a graphical tile information array for each field. For each finished city, a node is check whether it belongs to a carcassonne game tile where the current field is examined through the graphical information array. If yes, based on the opening of the city node, we could know which tile indices on the carcassonne game tile map belong to the finished city, and whether they are also belong to the examined field. If yes, then the city belong the field, and field points are counted for that finished city,

- **Counting points for cities, streets**

    - as mentioned in [section Feature tracking](#Feature-tracking), each node in the city/ street structure contains the carcassonne game tile ID. [The carcassonne game data] contains **the game tile IDs** and **their visual description in words**, and [their rotations are in another file][The carcassonne game data rotation]. All of carcassonne game data and their rotations are translated, and stored in the [assembly file][The carcassonne game data in assembly] without the visual description in words. **The game tile ID in [The carcassonne game data] and [their rotations][The carcassonne game data rotation] are the same**. **The visual images of each game tile ID** (but no corresponding IDs to the [The carcassonne game data]) are in the [The carcassonne game tile images]. **HOWEVER**, the game tile ID in [assembly file][The carcassonne game data in assembly] corresponds to the game tile id in [The carcassonne game data] as the [table-1](#table-1).

    <!-- Anchor Target -->
    <a id="table-1"></a>
    |   GTID in assembly|   GITD in excel data|
    |   ----|   ----|
    |**0**  |   **17**|
    |**1**  |   **1**|
    |2  |   2|
    |3  |   3|
    |.. |   ..|
    |16 |   16|
    |**17** |   **18**|
    |18 |   19|
    |19 |   20|
    |20 |   21|
    |.. |   ..|
    |31 |   32|   


    [The carcassonne game data]: ../../Carcassone_Data/carcassonne-tiles.xlsx
    [The carcassonne game data rotation]: ../../Carcassone_Data/tile-map.xlsx
    [The carcassonne game data in assembly]: ./source/carcas_data.s
    [The carcassonne game tile images]: ../../Carcassone_Data/CarcassoneTileGraphics.jpeg  

    - each node in city/street has their node id = the `rand_cat_id`. The game tile id without including its rotation relatives is `rand_cat_id` (i.e *CARCAS CAT TILE* - carcassonne category tile), while `rand_cat` indicates the game tile id with its rotation relatives (i.e exacetly the same idexing as in [`tiles_gbcMap_v2`](./source/carcas_data.s)). **Values of `rand_cat_id` = game tile IDs in [the assembly version of the game data][The carcassonne game data in assembly]. THIS IS WHAT USED IN THE GAME DEVELOPMENT.**

    -  
    
# Meeple

- at the moment, the background 1 has 

    - `carcassonne_full_map_layer1`: how many carcassonne tiles (3 x 3 tile) drawn and ther corresponding coordinates

    - `carcassonne_full_map_layer1_graphic`: their corresponding graphic

- at `MEEPLE_EXPLORE` : 
    
    - To sweep through the current fields: `KEY_R`
        
        - the `carcassonne_full_map_layer1_graphic` is updated -> drawn
    
    - To show the placed-down meeple on the game area, `KEY_L` (only once) 
    
    - to exit to the `GET_TILE`, `KEY_B`

    - to `MEEPLE_DECISION`, key select: before switch to `MEEPLE_DECISION`: there is a function (but BUGGY) to jump back the carcasonne tile just-put-down

        - The bug is probably when we move too far: when move back to the previous position, the bg2 (the carcassonne game graphic) is NOT RENDERED accordingly

            - solution:

                1. making the `render_cur_screen` and `render_bg_v2` to render the whole area (screen + buffer zone)

                2. and, render the (screen + buffer zone) on both bg2 + bg1 before switch to `MEEPLE_DECISION`

- at `MEEPLE_DECISION`

    - The cursor becomes arrow of size 1 tile, and can only within the carcasonne tile just-put-down
    
    - Version 20261107

        - to exit to the `GET_TILE`, `KEY_B`

            - because in this function, the cursor is moved in relative to the screen/camera, when exit, the cursor must be positioned back to its previous relative to the screen/camera (i.e ~ the center of the screen/camera)

            - The bug
                
                - the position returns to the position before pressing the key select in `MEEPLE_DECISION`. Reasons: in `MEEPLE_DECISION`, we are in move in the position reference to `asx_prev`; but when exit to `GET_TILE`, we return to move according to the old `asx` (i.e position during `MEEPLE_EXPLORE`)

                    - solution:

                        1. at the exit step, update the old `asx`: `asx = asx_prev;`. BUT this solution causes another BUG: when moving the cursor further away from the main current game area, if we press R to see the available file in shaded red, then the shaded is totally off from the current game area.

                            - solution: because the shading is on the bg1, when we updating the old `asx`, we only update bg2 (i.e the game area), while the bg1 still referred to the old `bg1_pt` therfore there is the off shaded field between the game area. to fix, we also update the old `bg1_pt`: `bg1_pt= bg1_pt_prev;`
    
    - version 20261109

        - put down a meeple: `KEY_A`

            - with the current way of working of `carcassonne_full_map`: the just-put-down carcassonne tile has the highest index. An element of `carcassonne_full_map` has the exact index of the cacarssonne graphic tile (i.e `rand_cat` = idx into elem of [`tiles_gbcMap_v2`](./source/carcas_data.s)) + its corresponding location in the game graphic area. 

            - ? how to match the cursor position  `sae_curr_x` to the matching tile in the just-put-down carcassonne tile ? (object/cursor move within the screen while the bg2+bg1 are static) -> test this out tomorrow instead of deducting?

                - Solution: no need to care about `sae_curr_x`, we just need to update the `carcassonne_full_map_layer1_graphic_meeple`, then the `render_bg_v2` is reused to render the meeple at the correct position.
            
            - after putting down the meeple, as the game rule (1 meeple /1 carcassonne game tile), the game state must be `GET_TILE`. BUT before exit to `GET_TILE`, we must update the cursor/screen relative position and the background scroll positions as in  `MEEPLE_EXPLORE` - `KEY_B`

            - TODO

                - check the condition whether the meeple is allowed to put downed?

                    - check whether any feature finsihed related to the just-put-down carcassonne tile. let the player retrieve their meeples realted to the finished features. mark the just-finished features, as a invalid area for the current meeple to de put down.

                        - NOTE

                            1. Because this event only happens when a carcassonne tile is put-down, this check must be moved to the game phase `PUT_DOWN_TILE` - `KEY_A` - `// POINT COUNT`

                            2. According to the game logic, the any finised feature happens must relate to the just-put-down tile.

                            3. A meeple can own maximum 1 feature / 1 type (either 1 city or 1 street or 1 church etc. But there is no way a meeple owns 2 cities or 2 streets, etc)

                            4. 1 feature / type can be owned by different meeples. for example, 1 city can be owned by 2 or 3 meeples. 

                            5. from 3. and 4. above, the player earns points only based on how many finished features which have been triggered by the just-put-down carcassonne tile.

                        - CURRENT BUGS

                            - The meeple put down has the wrong direction claim! 

                                - **DEBUG**: by showing the information of which node the meeple is linked to!
                                            -> even thoug the citi is finished, when the meeple is put on it, the meeple found the citi in the unfinished array instead of the finished array? Why
                                            -> because the condition inside the `for(iter=0; iter<meeple_ufeature_arr_sz; iter++)` is WRONG! -> apply the same changes to fix the bug in unfinished feature sweep to the finished feature sweep. it seems to work at the moment. 
                                            
                            - at `PUT_DOWN_TILE`, after two meeple successfully putting down, the player somehow gains 

                                - **DEBUG**: this is related to the `idx_just_fcity` is not reset when totally exit from the option of putting down meeple by pressing `KEY_B` in phase `MEEPLE_EXPLORE`. This is fixed by reseting `idx_just_fcity` in `MEEPLE_EXPLORE` when pressing `KEY_B`.

                            - Another BUG: after 3 first tiles, no more meeple can be put down!

                                - **DEBUG**: why???? because when there is only 1 feature node on the current tile, the `meeple_node_open_dir` = `NA_FEATURE` by default. This causes the bug because the later on in the algorithm,  `meeple_node_open_dir` is needed even if only 1 feature node existing.
                            
                        - when the feature is merged, the meeples which owns the cities related to the merged feature, must be updated

                            - solution: create func `node_exist_by_node_addr` in [feature_tracking.h](./include/feature_tracking.h). Use the func in game phase `PUT_DOWN_TILE`, to know know whether the address owned by the meeple exists in a finished feature.

                    - check which feature the meeple wants to claim (city/ street/ field, etc): using `carcassonne_full_map` to extract `car_tid` to be used idexing into `cas_tile_map_id`.

                    - ? reuse feature tracking functions: create the corresponding node -> check whether the node existing in any existing feature -> allowed to put down meeple = register the feature to the meeple. [see](#feature-end-open-flgs). The reused from feature tracking, `feature_end_open_flgs` - `amount_type_features_percatile` , `create_cartilemap_node` -> `node_exist_return_node`, `track_game_cities`, `track_game_fcities`

                - when valid put-down, check whether the related feature is gonna be merged?

                    - if merged, update all the meeples relating to this feature - to point for the same feature root

                    - if not, check whether the feature finished?

                        - if yes, let the meeple be retreived -> point count immediately for the owner of the meeple

                        - if not, continue the game loop `GET_TILE`

                - SOLUTION: 1 player structure (see [`player_data.h`](./include/player_data.h)) 


        - to not put down a meeple, `KEY_B` 
            
            - MUST: at the exit step, update the old `asx`: `asx = asx_prev;`, `bg1_pt= bg1_pt_prev;`
            
            - then, get back to `MEEPLE_EXPLORE`

# Title screen

- using bitmap to have the opening screen.

- **IMPORTANT**

    - when there is the transition from a setup of `REG_DISPCNT` to another different `REG_DISPCNT` setup, if the vram is not probaly reset; the residual will be clearly seen on the next graphic appears (e.g distorted graphic on background grpahics, wrong colors, etc).

    - Especially transit from bitmap (in title screen) to regular/affine backgrounds in the current game, if the `memset32(vid_mem_front...)` transfer the amount of the data > than what is expected from the destination capacity, then there is unexpected bugs. For example, `vid_mem_front` expects <= (240 * 160) (bytes), but 

        - if when loading the graphics into `vid_mem_front` with the size of `titleBitmapLen` (bytes) = (240 * 161), it is fine for the static bitmap graphic, but when it transits to the regular backgrounds, there is always a defects because of the overflow byte in the regular background graphic which can not be clear!.

        - because we want to reset the content from the bitmap to prepare for the regular backgrounds coming, the `memset32(vid_mem_front...)` in side the function `reset_vram` transfer `titleBitmapLen` (bytes) = (240 * 161) > capacity of `vid_mem_front`, it will causes hanging !. 

        - **THEREFORE, always respect the exact limit of the destination capacity** (with the help from gemini ai).

# General C language

- if a standard `.c` lib is included more than twice, there is no problem, because it is always guarded by `#ifndef .. #define .. #endif`?

    - sources [1](https://www.quora.com/In-C-language-if-we-include-the-same-header-file-twice-what-will-happen), [2](https://stackoverflow.com/questions/38504840/is-there-a-reason-why-someone-would-include-stdlib-h-twice), [3](https://softwareengineering.stackexchange.com/questions/384775/is-it-a-bad-practice-to-include-stdlib-header-file-from-a-header-file-correspond).

- the guarded `#ifndef .. #define .. #endif` in a `.c` lib, in modern c compilers, can be replaced with the directive `# pragma once`