#ifndef RENDER_H
#define RENDER_H

#include <tonc.h>
#include <stdlib.h> // abs()
#include "carcas_infos.h"

#define INIT_OBJ_X 104// [pixel]
#define INIT_OBJ_Y 56

#define INIT_BG_X_OFF  0x0088// = 136 [pixel]
#define INIT_BG_Y_OFF  0x00B0// = 176 [pixel]

#define SCR_WIDTH_uPx 240 // [pixel]
#define SCR_HEIGHT_uPx 160  

extern int map_width_unit_tile; // [TILE]
extern int map_height_unit_tile; // [TILE]

u32 map_to_reg_se_index(u32 tx, u32 ty, u32 pitch);
// [ctile] = 3x3 [tile]
// [tile] = 8x8 [pixel]
//					 = sae_curr_x		= sae_curr_y
void map_tile_to_ctile (int tile_x, int tile_y, s32* ctile_x, s32* ctile_y);

void wrapping_tile_coord (COORD_2D* tile_coord);

void map_ctile_to_tile (s32 ctile_x, s32 ctile_y, s32* tile_x, s32* tile_y, bool return_wrap_tile);

#endif