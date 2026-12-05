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

int map_width_unit_tile = 64; // [TILE]
int map_height_unit_tile = 64; // [TILE]

u32 map_to_reg_se_index(u32 tx, u32 ty, u32 pitch)
{
	u32 sbb= ((tx>>5)+(ty>>5)*(pitch>>5));

	return sbb*1024 + ((tx&31)+(ty&31)*32);
}
// [ctile] = 3x3 [tile]
// [tile] = 8x8 [pixel]
//					 = sae_curr_x		= sae_curr_y
void map_tile_to_ctile (int tile_x, int tile_y, s32* ctile_x, s32* ctile_y)
{
	// receive unit tile, return unit ctile

	s32 REFERENCE_CTILE = REF_CAR_TILE; // [ctile], ctile_dx = 20, ctile_dy=20, bcz index starts from 0
	s32 INIT_TILE_DX = (INIT_OBJ_X + (INIT_BG_X_OFF)) >> 3; // [tile]
	s32 INIT_TILE_DY = (INIT_OBJ_Y + (INIT_BG_Y_OFF)) >> 3; //

	s32 move_ctile_dx = ((tile_x - INIT_TILE_DX)/3);
	s32 move_ctile_dy = ((tile_y - INIT_TILE_DY)/3);
	s32 reminder_x=(abs(tile_x-INIT_TILE_DX))%3;
	s32 reminder_y=(abs(tile_y-INIT_TILE_DY))%3;
	if (tile_x >= 0)
	{
		*ctile_x = move_ctile_dx + REFERENCE_CTILE; // [ctile]	
	} 
	else
	{
		if (reminder_x == 0)
		{
			*ctile_x = move_ctile_dx + REFERENCE_CTILE;
		}
		else
		{
			*ctile_x = move_ctile_dx -1 + REFERENCE_CTILE;
		}
	}

	if(tile_y >= 0)
	{
		*ctile_y = move_ctile_dy + REFERENCE_CTILE;  
	}
	else
	{
		if (reminder_y == 0)
		{
			*ctile_y = move_ctile_dy + REFERENCE_CTILE;
		}
		else
		{
			*ctile_y = move_ctile_dy -1 + REFERENCE_CTILE;
		}
	}
}

void wrapping_tile_coord (COORD_2D* tile_coord)
{
	s32 tile_x_max = map_width_unit_tile -1, tile_y_max = map_height_unit_tile -1;
	s32 reminder_x = abs(tile_coord->x)%map_width_unit_tile,
		reminder_y = abs(tile_coord->y)%map_height_unit_tile;
	s32 quotient_x = abs(tile_coord->x)/map_width_unit_tile,
		quotient_y = abs(tile_coord->y)/map_height_unit_tile;

	if (tile_coord->x > tile_x_max) 
	{
		tile_coord->x = tile_coord->x - quotient_x*map_width_unit_tile;
	}
	if (tile_coord->x < 0)
	{
		if (reminder_x == 0)
		{
			tile_coord->x = quotient_x*map_width_unit_tile + tile_coord->x;
		}
		else
		{
			tile_coord->x = (quotient_x+1)*map_width_unit_tile + tile_coord->x;
		}
	}


	if (tile_coord->y > tile_y_max) 
	{
		tile_coord->y = tile_coord->y - quotient_y*map_height_unit_tile;
	}
	if (tile_coord->y < 0)
	{
		if (reminder_y == 0)
		{
			tile_coord->y = quotient_y*map_height_unit_tile + tile_coord->y;
		}
		else
		{
			tile_coord->y = (quotient_y+1)*map_height_unit_tile + tile_coord->y;
		}
	}  
}

void map_ctile_to_tile (s32 ctile_x, s32 ctile_y, s32* tile_x, s32* tile_y, bool return_wrap_tile)
{
	// receive unit ctile, return unit tile. Return the tile within the bg size !

	// must be within the bg size
	s32 REFERENCE_CTILE = REF_CAR_TILE; // [ctile], ctile_dx = 20, ctile_dy=20, bcz index starts from 0
	s32 INIT_TILE_DX = (INIT_OBJ_X + (INIT_BG_X_OFF)) >> 3; // [tile]
	s32 INIT_TILE_DY = (INIT_OBJ_Y + (INIT_BG_Y_OFF)) >> 3; // 
	s32 tile_x_max = map_width_unit_tile -1, tile_y_max = map_height_unit_tile -1;

	*tile_x = (ctile_x - REFERENCE_CTILE) * 3 + INIT_TILE_DX;
	*tile_y = (ctile_y - REFERENCE_CTILE)*3 + INIT_TILE_DY;
	if (return_wrap_tile == true)
	{
		COORD_2D wrap_tcoord;
		wrap_tcoord.x = *tile_x;
		wrap_tcoord.y = *tile_y;
		wrapping_tile_coord(&wrap_tcoord);
		*tile_x = wrap_tcoord.x;
		*tile_y = wrap_tcoord.y;
	}
	else
	{
		// nothing
	}

}

#endif