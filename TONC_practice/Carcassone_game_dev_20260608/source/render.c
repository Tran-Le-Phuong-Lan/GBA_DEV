#include "render.h"

int map_width_unit_tile = 64; // [TILE]
int map_height_unit_tile = 64; // [TILE]
int bg1_width_unit_tile = 64; // [TILE]
int bg1_height_unit_tile = 64; // [TILE]

void copy_graphic_arrays (CAS_TILE_MAP* arr_sc, int arr_sz_sc, CAS_TILE_MAP* arr_des, int arr_sz_des)
{
	int iter, iter_in;
	for (iter=0; iter<arr_sz_sc; iter++)
	{
		// because `CAS_TILE_MAP` is an array of 9 unsigned int
		// (see `TONC_practice/Carcassone_game_dev_20260608/include/carcas_infos.h`)
		for(iter_in=0; iter_in<9; iter_in++)
		{
			arr_des[iter][iter_in]=arr_sc[iter][iter_in];
			// arr_sz[iter][iter_in] for storing the vram tile index
		}
	}
}

void init_graphic_arrays (CAS_TILE_MAP* arr, int arr_sz)
{
	int iter, iter_in;
	for (iter=0; iter<arr_sz; iter++)
	{
		// because `CAS_TILE_MAP` is an array of 9 unsigned int
		// (see `TONC_practice/Carcassone_game_dev_20260608/include/carcas_infos.h`)
		for(iter_in=0; iter_in<9; iter_in++)
		{
			arr[iter][iter_in]=0;
			// arr_sz[iter][iter_in] for storing the vram tile index
		}
	}
}

COORD_2D convert_1D_to_2D_coord (s32 coord_1D, u32 map_width)
{
	COORD_2D result;
	result.x = coord_1D % map_width;
	result.y = coord_1D / map_width;
	return result;
}

// copy from tonc-example `sbb_reg` (TONC library for GBA),
// mapping the tile-coordinate to multiple-sbb regular background screen entry index,
// pitch = bg width (x_axis) in tile unit.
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

void _render_bg_v2 (s32 tile_prev_x, s32 tile_prev_y, s32 tile_cur_x, s32 tile_cur_y, CAR_MAP_INFO* car_fmap, SCR_ENTRY *bg_gba, 
	bool* mv_tflg, bool* update_tfg, COORD_2D* tst_start_ctile,COORD_2D* tst_end_ctile, COORD_2D* tst_render_tid)
{
	// move 1 ctile step in any direction x/y -> trigger render 1 col/ 1 row
	s32 SAFE_ZONE_R = (SCR_WIDTH_uPx -INIT_OBJ_X) /24 + 1, // [ctile], 1 ctile = 3x3 tile
		SAFE_ZONE_L = INIT_OBJ_X /24 +1, 
		SAFE_ZONE_T = INIT_OBJ_Y /24 +1,
		SAFE_ZONE_B = (SCR_HEIGHT_uPx - INIT_OBJ_Y) /24 +1;

	//			  false: not moved, true: moved
	bool mv_flg = false;
	
	if (tile_cur_x != tile_prev_x | tile_cur_y != tile_prev_y)
	{
		mv_flg = true;
	}
	else
	{
		mv_flg = false;
	}

	
	*mv_tflg = mv_flg;
	// -> find ctile coordinate for starting rendering
	// s32 ctile_x_str, ctile_x_end, ctile_y_str, ctile_y_end; // [ctile]
	COORD_2D reference_ctile, ctile_str, ctile_end;
	map_tile_to_ctile(tile_cur_x, tile_cur_y, &reference_ctile.x, &reference_ctile.y); // [ctile]
	ctile_str.x = reference_ctile.x - (SAFE_ZONE_L+1);
	ctile_str.y = reference_ctile.y - (SAFE_ZONE_T+1);
	ctile_end.x = ctile_str.x + (SAFE_ZONE_L + SAFE_ZONE_R +1);
	ctile_end.y = ctile_str.y + (SAFE_ZONE_T + SAFE_ZONE_B+1);
	// == DEBUG
		tst_start_ctile->x = ctile_str.x;
		tst_start_ctile->y = ctile_str.y;
		tst_end_ctile->x = ctile_end.x;
		tst_end_ctile->y = ctile_end.y;
	
		// 	COORD_2D tile_curr_coord;
		// 	// tile_curr_coord.x = tile_cur_x; //ERROR !!! HOW THE RENDER TILE = THE CURRENT TID!!!!
		// 	// tile_curr_coord.y = tile_cur_y;
		// 	map_ctile_to_tile(ctile_str.x, ctile_str.y, &tile_curr_coord.x, &tile_curr_coord.y, false);
		// 	// wrapping_tile_coord(&tile_curr_coord);
		// 	COORD_2D tile_render_coord;
		// 			tile_render_coord.x = tile_curr_coord.x + 0;
		// 			tile_render_coord.y = tile_curr_coord.y + 0;
		// 			wrapping_tile_coord(&tile_render_coord);
		// 			int se_idx = 0, sea_idx = 0;
		// 			sea_idx = tile_render_coord.y*map_width_unit_tile + tile_render_coord.x; 
		// tst_render_tid->x = tile_render_coord.x;
		// tst_render_tid->y = tile_render_coord.y;
	// == DEBUG
	if (mv_flg == true) 
	{
		*update_tfg = mv_flg;
		// rendering the whole surrounding of 
		// the (screen+buffer zone (to fix the misalign screen size and conceptual map grid))
		s32 iter_x_ctile, iter_y_ctile;
		for (iter_y_ctile = ctile_str.y; iter_y_ctile < ctile_end.y + 1; iter_y_ctile += 1)
		{
			for (iter_x_ctile= ctile_str.x; iter_x_ctile < ctile_end.x +1; iter_x_ctile +=1)
			{
				int car_map_id;
				CAS_TILE_MAP* car_map_ptr = NULL;
				int car_off_vram = 0;
				int car_map_curr_coord = iter_y_ctile * CAR_MAP_WIDTH_x + iter_x_ctile;
				// must not use 1d idx to assess the 2d border -> it is wrong
				if (iter_y_ctile >= 0 && iter_y_ctile < CAR_MAP_HEIGHT_y 
					&& iter_x_ctile >= 0 && iter_x_ctile < CAR_MAP_WIDTH_x)
				{
					// the ctile is within the conceptual map
					// extract the CAR MAP TID
					car_map_id = CAR_BG_ID;
					int iter =0;
					for(iter=0; iter < CAR_TILES_MAX; iter +=1)
					{
						if(car_map_curr_coord == car_fmap[iter].car_map_coord)
						{
							// existent a car map tile in the conceptual map
							car_map_id = car_fmap[iter].car_tid;
						}
					}
					
					if (car_map_id == CAR_BG_ID)
					{
						car_map_ptr = bg_tile_map_id;
						car_map_id = 1;
						car_off_vram = 0;
					}
					else
					{
						car_map_ptr = cas_tile_map_id;
						car_off_vram = CAR_TILE_OFFSET_IN_VRAM;
					}
				}
				else
				{
					// outside of the CAR MAP, it should be transparent background
					car_map_ptr = bg_tile_map_id;
					car_map_id = 0;
					car_off_vram = 0;
				}

				if (iter_y_ctile == ctile_str.y | iter_y_ctile == ctile_end.y)
				{
					// start render the whole row
					int se_idx = 0, sea_idx = 0;
					COORD_2D tile_curr_coord;
					map_ctile_to_tile(iter_x_ctile, iter_y_ctile, &tile_curr_coord.x, &tile_curr_coord.y, false);
					COORD_2D tile_render_coord;
				
					// put down the starter tile
					int cas_r, cas_col;
					for (cas_r = 0; cas_r < 3; cas_r++)
					{
						for (cas_col=0; cas_col<3; cas_col++)
						{
							tile_render_coord.x = tile_curr_coord.x + cas_col;
							tile_render_coord.y = tile_curr_coord.y + cas_r;
							wrapping_tile_coord(&tile_render_coord);
							sea_idx = tile_render_coord.y*map_width_unit_tile + tile_render_coord.x; 

							se_idx = sea_idx >> 1;
							if (sea_idx % 2 == 0)
							{
								// write to lower 8-bit of pse, preseve the higher 8-bit of pse
								//														0 = CARCASONNE CAT 0 = STARTER TILE
								bg_gba[se_idx] = (bg_gba[se_idx] & 0xFF00) | ((car_map_ptr[car_map_id][cas_r*3 + cas_col]+car_off_vram) & 0x00FF);
							}
							else
							{
								// write higer 8-bit of pse, preserve the lower 8 bit of pse
								bg_gba[se_idx] = (bg_gba[se_idx] & 0x00FF) | (((car_map_ptr[car_map_id][cas_r*3 + cas_col]+car_off_vram)<<8)  & 0xFF00);
							}
						}
					}
				}

			
				if (iter_x_ctile == ctile_str.x | iter_x_ctile == ctile_end.x)
				{
					// render the whole column
					// start render
					int se_idx = 0, sea_idx = 0;
					COORD_2D tile_curr_coord;
					map_ctile_to_tile(iter_x_ctile, iter_y_ctile, &tile_curr_coord.x, &tile_curr_coord.y, false);
					COORD_2D tile_render_coord;
				
					// put down the starter tile
					int cas_r, cas_col;
					for (cas_r = 0; cas_r < 3; cas_r++)
					{
						for (cas_col=0; cas_col<3; cas_col++)
						{
							tile_render_coord.x = tile_curr_coord.x + cas_col;
							tile_render_coord.y = tile_curr_coord.y + cas_r;
							wrapping_tile_coord(&tile_render_coord);
							sea_idx = tile_render_coord.y*map_width_unit_tile + tile_render_coord.x; 

							se_idx = sea_idx >> 1;
							if (sea_idx % 2 == 0)
							{
								// write to lower 8-bit of pse, preseve the higher 8-bit of pse
								//														0 = CARCASONNE CAT 0 = STARTER TILE
								bg_gba[se_idx] = (bg_gba[se_idx] & 0xFF00) | ((car_map_ptr[car_map_id][cas_r*3 + cas_col]+car_off_vram) & 0x00FF);
							}
							else
							{
								// write higer 8-bit of pse, preserve the lower 8 bit of pse
								bg_gba[se_idx] = (bg_gba[se_idx] & 0x00FF) | (((car_map_ptr[car_map_id][cas_r*3 + cas_col]+car_off_vram)<<8)  & 0xFF00);
							}
						}
					}
				}
			}

		} 

	}
	else
	{
		// no render
	}

}

void render_bg_v2 (s32 tile_prev_x, s32 tile_prev_y, s32 tile_cur_x, s32 tile_cur_y, 
					CAR_MAP_INFO* car_fmap, SCR_ENTRY *bg_gba,
					CAR_MAP_INFO* car_fmap_layer1, SCR_ENTRY *bg1_gba, CAS_TILE_MAP* car_fmap_layer1_graphic,
					// ! the graphical on the layer 1 is dynamic.
					bool* mv_tflg, bool* update_tfg, COORD_2D* tst_start_ctile,COORD_2D* tst_end_ctile, COORD_2D* tst_render_tid)
{
	// This `render_bg_v2` renders the **bg2 aff**
	// and **bg1 reg**. Both has 8bit/pixel format,
	// and they share the palette.

	// move 1 ctile step in any direction x/y -> trigger render 1 col/ 1 row
	s32 SAFE_ZONE_R = (SCR_WIDTH_uPx -INIT_OBJ_X) /24 + 1, // [ctile], 1 ctile = 3x3 tile
		SAFE_ZONE_L = INIT_OBJ_X /24 +1, 
		SAFE_ZONE_T = INIT_OBJ_Y /24 +1,
		SAFE_ZONE_B = (SCR_HEIGHT_uPx - INIT_OBJ_Y) /24 +1;

	//			  false: not moved, true: moved
	bool mv_flg = false;
	
	// TODO
	mv_flg = true;
	// if (tile_cur_x != tile_prev_x | tile_cur_y != tile_prev_y)
	// {
	// 	mv_flg = true;
	// }
	// else
	// {
	// 	mv_flg = false;
	// }

	*mv_tflg = mv_flg;
	// -> find ctile coordinate for starting rendering
	// s32 ctile_x_str, ctile_x_end, ctile_y_str, ctile_y_end; // [ctile]
	COORD_2D reference_ctile, ctile_str, ctile_end;
	map_tile_to_ctile(tile_cur_x, tile_cur_y, &reference_ctile.x, &reference_ctile.y); // [ctile]
	ctile_str.x = reference_ctile.x - (SAFE_ZONE_L+1);
	ctile_str.y = reference_ctile.y - (SAFE_ZONE_T+1);
	ctile_end.x = ctile_str.x + (SAFE_ZONE_L + SAFE_ZONE_R +1);
	ctile_end.y = ctile_str.y + (SAFE_ZONE_T + SAFE_ZONE_B+1);
	// == DEBUG
		tst_start_ctile->x = ctile_str.x;
		tst_start_ctile->y = ctile_str.y;
		tst_end_ctile->x = ctile_end.x;
		tst_end_ctile->y = ctile_end.y;
	
		// 	COORD_2D tile_curr_coord;
		// 	// tile_curr_coord.x = tile_cur_x; //ERROR !!! HOW THE RENDER TILE = THE CURRENT TID!!!!
		// 	// tile_curr_coord.y = tile_cur_y;
		// 	map_ctile_to_tile(ctile_str.x, ctile_str.y, &tile_curr_coord.x, &tile_curr_coord.y, false);
		// 	// wrapping_tile_coord(&tile_curr_coord);
		// 	COORD_2D tile_render_coord;
		// 			tile_render_coord.x = tile_curr_coord.x + 0;
		// 			tile_render_coord.y = tile_curr_coord.y + 0;
		// 			wrapping_tile_coord(&tile_render_coord);
		// 			int se_idx = 0, sea_idx = 0;
		// 			sea_idx = tile_render_coord.y*map_width_unit_tile + tile_render_coord.x; 
		// tst_render_tid->x = tile_render_coord.x;
		// tst_render_tid->y = tile_render_coord.y;
	// == DEBUG
	if (mv_flg == true) 
	{
		*update_tfg = mv_flg;
		// rendering the whole of 
		// the (screen+buffer zone)
		s32 iter_x_ctile, iter_y_ctile;
		for (iter_y_ctile = ctile_str.y; iter_y_ctile < ctile_end.y + 1; iter_y_ctile += 1)
		{
			for (iter_x_ctile= ctile_str.x; iter_x_ctile < ctile_end.x +1; iter_x_ctile +=1)
			{
				int car_map_id, car_map_layer1_id;
				CAS_TILE_MAP *car_map_ptr = NULL, *car_map_layer1_ptr = NULL;
				int car_off_vram = 0;
				int car_map_curr_coord = iter_y_ctile * CAR_MAP_WIDTH_x + iter_x_ctile;
				// must not use 1d idx to assess the 2d border -> it is wrong
				if (iter_y_ctile >= 0 && iter_y_ctile < CAR_MAP_HEIGHT_y 
					&& iter_x_ctile >= 0 && iter_x_ctile < CAR_MAP_WIDTH_x)
				{
					// the ctile is within the conceptual map
					// extract the CAR MAP TID
					car_map_id = CAR_BG_ID;
					car_map_layer1_id = CAR_BG_ID;
					int iter =0;
					for(iter=0; iter < CAR_TILES_MAX; iter +=1)
					{
						if(car_map_curr_coord == car_fmap[iter].car_map_coord)
						{
							// existent a car map tile in the conceptual map
							car_map_id = car_fmap[iter].car_tid;
							car_map_layer1_id = car_fmap_layer1[iter].car_tid;
						}
					}
					// main carcassonne map on bg2 aff
					if (car_map_id == CAR_BG_ID)
					{
						car_map_ptr = bg_tile_map_id;
						car_map_id = 1;
						car_off_vram = 0;
					}
					else
					{
						car_map_ptr = cas_tile_map_id;
						car_off_vram = CAR_TILE_OFFSET_IN_VRAM;
					}

					// carcassonne info map on bg1 reg
					// if car_map_layer1_id == CAR_BG_ID, 
					// then no graphical infomation is stored at this position in bg1
					// it should be transparent
					if (car_map_layer1_id == CAR_BG_ID)
					{
						// reuse tiles from bg2 aff, 
						// because bg1 reg and bg2 aff share the same graphical tile format.
						// the `bg_tile_map_id` can be reused for bg1.
						// Because the transparent tile of bg1 is @ index 0 
						// (see `TONC_practice/Carcassone_game_dev_20260608/source/tiles-bg1.s`),
						// `bg_tile_map_id[1]` , if used for bg1, is a transparent ctile 
						// (see `TONC_practice/Carcassone_game_dev_20260608/include/carcas_infos.h` 
						// and `TONC_practice/Carcassone_game_dev_20260608/source/carcas_data.s`).
						car_map_layer1_ptr = bg_tile_map_id;
						car_map_layer1_id = 1;
					}
					else
					{
						car_map_layer1_ptr = car_fmap_layer1_graphic;
					}
	
				}
				else
				{
					// outside of the CAR MAP, it should be transparent background
					// bg2 aff
					car_map_ptr = bg_tile_map_id;
					car_map_id = 0;
					car_off_vram = 0;

					// bg1
					car_map_layer1_ptr = bg_tile_map_id;
					car_map_layer1_id = 1;
				}

				// if (iter_y_ctile == ctile_str.y | iter_y_ctile == ctile_end.y)
				// {
					// start render the whole row
					int se_idx = 0, sea_idx = 0;
					COORD_2D tile_curr_coord;
					map_ctile_to_tile(iter_x_ctile, iter_y_ctile, &tile_curr_coord.x, &tile_curr_coord.y, false);
					COORD_2D tile_render_coord;
				
					int cas_r, cas_col;
					for (cas_r = 0; cas_r < 3; cas_r++)
					{
						for (cas_col=0; cas_col<3; cas_col++)
						{
							tile_render_coord.x = tile_curr_coord.x + cas_col;
							tile_render_coord.y = tile_curr_coord.y + cas_r;
							wrapping_tile_coord(&tile_render_coord);

							// bg2 aff
							sea_idx = tile_render_coord.y*map_width_unit_tile + tile_render_coord.x; 
							se_idx = sea_idx >> 1;
							if (sea_idx % 2 == 0)
							{
								// write to lower 8-bit of pse, preseve the higher 8-bit of pse
								//														0 = CARCASONNE CAT 0 = STARTER TILE
								bg_gba[se_idx] = (bg_gba[se_idx] & 0xFF00) | ((car_map_ptr[car_map_id][cas_r*3 + cas_col]+car_off_vram) & 0x00FF);
							}
							else
							{
								// write higer 8-bit of pse, preserve the lower 8 bit of pse
								bg_gba[se_idx] = (bg_gba[se_idx] & 0x00FF) | (((car_map_ptr[car_map_id][cas_r*3 + cas_col]+car_off_vram)<<8)  & 0xFF00);
							}

							// bg1 reg
							se_idx = map_to_reg_se_index(tile_render_coord.x, tile_render_coord.y, bg1_width_unit_tile); 
							bg1_gba[se_idx] = car_map_layer1_ptr[car_map_layer1_id][cas_r*3 + cas_col];

						}
					}
				// }

			
				// if (iter_x_ctile == ctile_str.x | iter_x_ctile == ctile_end.x)
				// {
					// // render the whole column
					// // start render
					// int se_idx = 0, sea_idx = 0;
					// COORD_2D tile_curr_coord;
					// map_ctile_to_tile(iter_x_ctile, iter_y_ctile, &tile_curr_coord.x, &tile_curr_coord.y, false);
					// COORD_2D tile_render_coord;
				
					// int cas_r, cas_col;
					// for (cas_r = 0; cas_r < 3; cas_r++)
					// {
					// 	for (cas_col=0; cas_col<3; cas_col++)
					// 	{
					// 		tile_render_coord.x = tile_curr_coord.x + cas_col;
					// 		tile_render_coord.y = tile_curr_coord.y + cas_r;
					// 		wrapping_tile_coord(&tile_render_coord);

					// 		// bg2 aff
					// 		sea_idx = tile_render_coord.y*map_width_unit_tile + tile_render_coord.x; 
					// 		se_idx = sea_idx >> 1;
					// 		if (sea_idx % 2 == 0)
					// 		{
					// 			// write to lower 8-bit of pse, preseve the higher 8-bit of pse
					// 			//														0 = CARCASONNE CAT 0 = STARTER TILE
					// 			bg_gba[se_idx] = (bg_gba[se_idx] & 0xFF00) | ((car_map_ptr[car_map_id][cas_r*3 + cas_col]+car_off_vram) & 0x00FF);
					// 		}
					// 		else
					// 		{
					// 			// write higer 8-bit of pse, preserve the lower 8 bit of pse
					// 			bg_gba[se_idx] = (bg_gba[se_idx] & 0x00FF) | (((car_map_ptr[car_map_id][cas_r*3 + cas_col]+car_off_vram)<<8)  & 0xFF00);
					// 		}

					// 		// bg1 reg
					// 		se_idx = map_to_reg_se_index(tile_render_coord.x, tile_render_coord.y, bg1_width_unit_tile); 
					// 		bg1_gba[se_idx] = car_map_layer1_ptr[car_map_layer1_id][cas_r*3 + cas_col];
					// 	}
					// }
				// }
			}

		} 

	}
	else
	{
		// no render
	}


}

void render_cur_screen (s32 tile_prev_x, s32 tile_prev_y, s32 tile_cur_x, s32 tile_cur_y, 
	CAR_MAP_INFO* car_fmap_layer1, SCR_ENTRY *bg1_gba, CAS_TILE_MAP* car_fmap_layer1_graphic,
	bool* mv_tflg, bool* update_tfg, COORD_2D* tst_start_ctile,COORD_2D* tst_end_ctile, COORD_2D* tst_render_tid)
{
	// The DIFFERENCE between `render_cur_screen` vs `render_bg_v2`:
	// - `render_cur_screen` = the inside area defined by the combination of 
	// `SAFE_ZONE_R`, `SAFE_ZONE_L`, `SAFE_ZONE_T`, `SAFE_ZONE_B` (see the code below)
	// - `render_bg_v2` = the border area defined by the same combination of parameters above. 

	// This `render_cur_screen` renders the **bg1 reg**

	// move 1 ctile step in any direction x/y -> trigger render 1 col/ 1 row
	s32 SAFE_ZONE_R = (SCR_WIDTH_uPx -INIT_OBJ_X) /24 + 5, // [ctile], 1 ctile = 3x3 tile
		SAFE_ZONE_L = INIT_OBJ_X /24 +5, 
		SAFE_ZONE_T = INIT_OBJ_Y /24 +5,
		SAFE_ZONE_B = (SCR_HEIGHT_uPx - INIT_OBJ_Y) /24 +5;

	//			  false: not moved, true: moved
	bool mv_flg = false;
	
	if (tile_cur_x != tile_prev_x | tile_cur_y != tile_prev_y)
	{
		mv_flg = true;
	}
	else
	{
		mv_flg = false;
	}

	
	*mv_tflg = mv_flg;
	// -> find ctile coordinate for starting rendering
	// s32 ctile_x_str, ctile_x_end, ctile_y_str, ctile_y_end; // [ctile]
	COORD_2D reference_ctile, ctile_str, ctile_end;
	map_tile_to_ctile(tile_cur_x, tile_cur_y, &reference_ctile.x, &reference_ctile.y); // [ctile]
	ctile_str.x = reference_ctile.x - (SAFE_ZONE_L+1);
	ctile_str.y = reference_ctile.y - (SAFE_ZONE_T+1);
	ctile_end.x = ctile_str.x + (SAFE_ZONE_L + SAFE_ZONE_R +1);
	ctile_end.y = ctile_str.y + (SAFE_ZONE_T + SAFE_ZONE_B+1);
	// == DEBUG
		tst_start_ctile->x = ctile_str.x;
		tst_start_ctile->y = ctile_str.y;
		tst_end_ctile->x = ctile_end.x;
		tst_end_ctile->y = ctile_end.y;
	
		// 	COORD_2D tile_curr_coord;
		// 	// tile_curr_coord.x = tile_cur_x; //ERROR !!! HOW THE RENDER TILE = THE CURRENT TID!!!!
		// 	// tile_curr_coord.y = tile_cur_y;
		// 	map_ctile_to_tile(ctile_str.x, ctile_str.y, &tile_curr_coord.x, &tile_curr_coord.y, false);
		// 	// wrapping_tile_coord(&tile_curr_coord);
		// 	COORD_2D tile_render_coord;
		// 			tile_render_coord.x = tile_curr_coord.x + 0;
		// 			tile_render_coord.y = tile_curr_coord.y + 0;
		// 			wrapping_tile_coord(&tile_render_coord);
		// 			int se_idx = 0, sea_idx = 0;
		// 			sea_idx = tile_render_coord.y*map_width_unit_tile + tile_render_coord.x; 
		// tst_render_tid->x = tile_render_coord.x;
		// tst_render_tid->y = tile_render_coord.y;
	// == DEBUG
	if (mv_flg == false) // not moved -> rendering the inside of the screen
	{
		*update_tfg = mv_flg;
		// rendering the whole 
		// the (screen+buffer zone)
		s32 iter_x_ctile, iter_y_ctile;
		for (iter_y_ctile = ctile_str.y; iter_y_ctile < ctile_end.y + 1; iter_y_ctile += 1)
		{
			for (iter_x_ctile= ctile_str.x; iter_x_ctile < ctile_end.x +1; iter_x_ctile +=1)
			{
				int car_map_layer1_id;
				CAS_TILE_MAP *car_map_layer1_ptr = NULL;
				int car_map_curr_coord = iter_y_ctile * CAR_MAP_WIDTH_x + iter_x_ctile;
				// must not use 1d idx to assess the 2d border -> it is wrong
				if (iter_y_ctile >= 0 && iter_y_ctile < CAR_MAP_HEIGHT_y 
					&& iter_x_ctile >= 0 && iter_x_ctile < CAR_MAP_WIDTH_x)
				{
					// the ctile is within the conceptual map
					// extract the CAR MAP TID
					car_map_layer1_id = CAR_BG_ID;
					int iter =0;
					for(iter; iter < CAR_TILES_MAX; iter +=1)
					{
						if(car_map_curr_coord == car_fmap_layer1[iter].car_map_coord)
						{
							// existent a car map tile in the conceptual map
							car_map_layer1_id = car_fmap_layer1[iter].car_tid;
						}
					}

					// carcassonne info map on bg1 reg
					// if car_map_layer1_id == CAR_BG_ID, 
					// then no graphical infomation is stored at this position in bg1
					// it should be transparent
					if (car_map_layer1_id == CAR_BG_ID)
					{
						// reuse tiles from bg2 aff, 
						// because bg1 reg and bg2 aff share the same graphical tile format.
						// the `bg_tile_map_id` can be reused for bg1.
						// Because the transparent tile of bg1 is @ index 0 
						// (see `TONC_practice/Carcassone_game_dev_20260608/source/tiles-bg1.s`),
						// `bg_tile_map_id[1]` , if used for bg1, is a transparent ctile 
						// (see `TONC_practice/Carcassone_game_dev_20260608/include/carcas_infos.h` 
						// and `TONC_practice/Carcassone_game_dev_20260608/source/carcas_data.s`).
						car_map_layer1_ptr = bg_tile_map_id;
						car_map_layer1_id = 1;
					}
					else
					{
						car_map_layer1_ptr = car_fmap_layer1_graphic;
					}
	
				}
				else
				{
					// bg1
					car_map_layer1_ptr = bg_tile_map_id;
					car_map_layer1_id = 1;
				}

				// inside area of the (screen + buffer zone)
				// if (iter_y_ctile > ctile_str.y & iter_y_ctile < ctile_end.y)
				// {
					// start render the whole row
					int se_idx = 0, sea_idx = 0;
					COORD_2D tile_curr_coord;
					map_ctile_to_tile(iter_x_ctile, iter_y_ctile, &tile_curr_coord.x, &tile_curr_coord.y, false);
					COORD_2D tile_render_coord;
				
					int cas_r, cas_col;
					for (cas_r = 0; cas_r < 3; cas_r++)
					{
						for (cas_col=0; cas_col<3; cas_col++)
						{
							tile_render_coord.x = tile_curr_coord.x + cas_col;
							tile_render_coord.y = tile_curr_coord.y + cas_r;
							wrapping_tile_coord(&tile_render_coord);

							// bg1 reg
							se_idx = map_to_reg_se_index(tile_render_coord.x, tile_render_coord.y, bg1_width_unit_tile); 
							bg1_gba[se_idx] = car_map_layer1_ptr[car_map_layer1_id][cas_r*3 + cas_col];

						}
					}
				// }

			}

		}

	}
	else
	{
		// no render
	}


}