#ifndef RENDER_H
#define RENDER_H

#include <tonc.h>
#include <stdlib.h> // abs()
#include "carcas_infos.h"
#include "carcas_data.h"

#define INIT_OBJ_X 104// [pixel]
#define INIT_OBJ_Y 56

#define INIT_BG_X_OFF  0x0088// = 136 [pixel]
#define INIT_BG_Y_OFF  0x00B0// = 176 [pixel]

#define SCR_WIDTH_uPx 240 // [pixel]
#define SCR_HEIGHT_uPx 160  

extern int map_width_unit_tile; // [TILE]
extern int map_height_unit_tile; // [TILE]
extern int bg1_width_unit_tile; // [TILE]
extern int bg1_height_unit_tile; // [TILE]

void copy_graphic_arrays (CAS_TILE_MAP* arr_sc, int arr_sz_sc, CAS_TILE_MAP* arr_des, int arr_sz_des);
void init_graphic_arrays (CAS_TILE_MAP* arr, int arr_sz);

COORD_2D convert_1D_to_2D_coord (s32 coord_1D, u32 map_width);

u32 map_to_reg_se_index(u32 tx, u32 ty, u32 pitch);
// [ctile] = 3x3 [tile]
// [tile] = 8x8 [pixel]
//					 = sae_curr_x		= sae_curr_y
void map_tile_to_ctile (int tile_x, int tile_y, s32* ctile_x, s32* ctile_y);

void wrapping_tile_coord (COORD_2D* tile_coord);

void map_ctile_to_tile (s32 ctile_x, s32 ctile_y, s32* tile_x, s32* tile_y, bool return_wrap_tile);

void render_bg_v2 (s32 tile_prev_x, s32 tile_prev_y, s32 tile_cur_x, s32 tile_cur_y, 
					CAR_MAP_INFO* car_fmap, SCR_ENTRY *bg_gba,
					CAR_MAP_INFO* car_fmap_layer1, SCR_ENTRY *bg1_gba, CAS_TILE_MAP* car_fmap_layer1_graphic,
					// ! the graphical on the layer 1 is dynamic.
					bool* mv_tflg, bool* update_tfg, COORD_2D* tst_start_ctile,COORD_2D* tst_end_ctile, COORD_2D* tst_render_tid);
void render_cur_screen (s32 tile_prev_x, s32 tile_prev_y, s32 tile_cur_x, s32 tile_cur_y, 
	CAR_MAP_INFO* car_fmap_layer1, SCR_ENTRY *bg1_gba, CAS_TILE_MAP* car_fmap_layer1_graphic,
	bool* mv_tflg, bool* update_tfg, COORD_2D* tst_start_ctile,COORD_2D* tst_end_ctile, COORD_2D* tst_render_tid);
#endif