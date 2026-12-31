//
// reference: obj_demo.c, sbb_aff.c, 
// Carcassonne GBA
// 20250115 - , Tran Le Phuong Lan & David Guttandin
// 

#include <stdio.h>
#include <stdlib.h> // abs()
#include <math.h> // ceil(), floor()
#include "carcas_infos.h"
#include "feature_tracking.h"
#include "render.h"

#include <tonc.h>
#include "tiles-2meebles.h"
#include "carcas_data.h"
#include "tiles-bg1.h"
#include "carcas_libs.h"

#include <maxmod.h>
#include "soundbank.h"
#include "soundbank_bin.h"
#include "tonc_input.h"
#include "tonc_memdef.h"

#include"title.h"s
#include "tonc_memmap.h"

// ===========
// DEBUG
// ===========
#ifndef DEBUG
#define DEBUG 0
#endif

// ===========
// OBJ/ SPRITE
// ===========
OBJ_ATTR obj_buffer[128];
OBJ_AFFINE *obj_aff_buffer= (OBJ_AFFINE*)obj_buffer;

// #define INIT_OBJ_X 104// [pixel]
// #define INIT_OBJ_Y 56

// ===========
// BG 2, afiine - main conceptual, dynamic carcassonne game map
// ===========
BG_AFFINE bgaff; // .8f = the last eight bit representing the fractional, 1 fraction = 1/256 [pixel]

// #define INIT_BG_X_OFF  0x0088// = 136 [pixel]
// #define INIT_BG_Y_OFF  0x00B0// = 176 [pixel]

#define CBB_0  0
// 1 CBB = 8 SBBs
// 1 SBB either = 2048 byte long  = 64 TILEs (1 TILE 8x8p@ 4bpp = 32 bytes) = 32 TILE8s (1 TILE8 8x8p@ 8bpp = 64 bytes)
// 		 or = 32 x 32 [tile] regular map (bcz 1 SE = 16 bits = 2 bytes) = 64 x 32 [tile] aff map (1 SAE = 8 bit = 1 byte)
// In this context, we store 28 Tiles from 0th CBB ~ 0th SBB in 0th CBB 
#define SBB_0  2// 64x64 tile map = 2 SBBs -> this background consumes (se_mem[2], se_mem[3])
// typedef u8  SCR_AFF_ENTRY, SAE;		//!< Type for affine screen entries (tonc_types)
// typedef u16 SCR_ENTRY, SE;			//!< Type for screen entries
SCR_ENTRY *bg2_map= se_mem[SBB_0];
// aff bg 64 x 64 tile = 2 SBBs 
// int map_width_unit_tile = 64; // [TILE]
// int map_height_unit_tile = 64; // [TILE]
// because of 2 manual tile added manually (background tile, transparent tile)
// #define CAR_TILE_OFFSET_IN_VRAM 2

// ===========
// BG 0 - TEXT 
// ===========
#define CBB_0_TEXT 2  // tiles for text	
#define SBB_0_TEXT 31 // map for text

// ===========
// BG 1 - meeples, indications
// ===========
// use DTILE = 8x8p x 8bpp, share the same pallette with BG 2- affine
#define CBB_0_BG1  1
#define SBB_0_BG1  4 // 64x64 tile map = 4 sbbs = (se_mem[4], se_mem[5], se_mem[6], se_mem[7])

SCR_ENTRY *bg1_map= se_mem[SBB_0_BG1];
// int bg1_width_unit_tile = 64; // [TILE]
// int bg1_height_unit_tile = 64; // [TILE]
BG_POINT bg1_pt = {INIT_BG_X_OFF,INIT_BG_Y_OFF};


void init_map_info(CAR_MAP_INFO* full_map)
{
	int iter;
	for(iter=0; iter < CAR_TILES_MAX; iter+=1)
	{
		full_map[iter].car_tid = CAR_BG_ID;
		full_map[iter].car_map_coord = -1;

	}
}

// === 
// 0. MISC 
// ===

void win_textbox(int bgnr, int left, int top, int right, int bottom, int bldy)
{
	REG_WIN0H= left<<8 | right; 
	REG_WIN0V=  top<<8 | bottom;
	REG_WIN0CNT= WIN_ALL | WIN_BLD;
	REG_WINOUTCNT= WIN_ALL;

	REG_BLDCNT= (BLD_ALL&~BIT(bgnr)) | BLD_BLACK;
	REG_BLDY= bldy; // fade levels

	REG_DISPCNT |= DCNT_WIN0;

	tte_set_margins(left, top, right, bottom);
}

void init_reg_bg ()
{

	// == initialize affine background 2
	// REG_BG2CNT= BG_CBB(CBB_0) | BG_SBB(SBB_0) | BG_AFF_32x32; 
	REG_BG2CNT= BG_CBB(CBB_0) | BG_SBB(SBB_0) | BG_AFF_64x64 | BG_WRAP;
	// REG_BG2CNT= BG_CBB(CBB_0) | BG_SBB(SBB_0) | BG_AFF_64x64; 
	// set the initial position of the screen
	bgaff.pa = bg_aff_default.pa;
	bgaff.pb = bg_aff_default.pb;
	bgaff.pc = bg_aff_default.pc;
	bgaff.pd = bg_aff_default.pd;
	bgaff.dx = INIT_BG_X_OFF<<8; // = ... [pixel] to the right 
	bgaff.dy = INIT_BG_Y_OFF<<8;
	REG_BG_AFFINE[2]= bgaff;

	// Place the bg tile 
	// into VRAM: cbb == 0
	// tid for Carcassonne graphic starts from 1, tid 0 is the bg tile.
	memcpy32(&tile8_mem[CBB_0][0], tiles_2meeblesTiles, tiles_2meeblesTilesLen/sizeof(u32));

	// no palette, only 256 colors
	memcpy32(pal_bg_mem, tiles_2meeblesPal, tiles_2meeblesPalLen/sizeof(u32));
}

void init_reg_obj ()
{	
	// SPrite is 8x8p@8bpp, bcz it shares data with the background (8x8p@8bpp)

	// load in 256 palette (shared data with the background), 
	memcpy32(pal_obj_mem, tiles_2meeblesPal, tiles_2meeblesPalLen/sizeof(u32));
	
	
	// Place the cursor/sprite
	// into VRAM: LOW obj memory (cbb == 4)
	// tile_mem[4][0] = tiles[0];
	// first graphic is loaded in the func `draw_func` - game state `PUT_DOWN_TILE`

}

// === 
// 3. POINT COUNT 
// ===

void init_reg_bg1 ()
{

	// // == initialize regular background 1
	// REG_BG1CNT= BG_CBB(CBB_0_BG1) | BG_SBB(SBB_0_BG1) | BG_REG_64x64 | BG_WRAP;
	// set the initial position of the screen same as bg2-aff
	REG_BG_OFS[1]=bg1_pt;

	// == initialize regular background 1, 8bpp. Because it will share graphic data with affine background, affine bg is always 8bpp.
	REG_BG1CNT= BG_CBB(CBB_0_BG1) | BG_SBB(SBB_0_BG1) | BG_REG_64x64 | BG_8BPP;
											  // BG size: 32x32 DTILE
	// The first tile is an empty tile. Because when inited, the bg uses its first tile to render the whole background as default
	// share palette with bg2-aff
	memcpy32(&tile8_mem[CBB_0_BG1][0], tiles_bg1Tiles, tiles_bg1TilesLen/sizeof(u32));
}

// void init_graphic_arrays (CAS_TILE_MAP* arr, int arr_sz)
// {
// 	int iter, iter_in;
// 	for (iter=0; iter<arr_sz; iter++)
// 	{
// 		// because `CAS_TILE_MAP` is an array of 9 unsigned int
// 		// (see `TONC_practice/Carcassone_game_dev_20260608/include/carcas_infos.h`)
// 		for(iter_in=0; iter_in<9; iter_in++)
// 		{
// 			arr[iter][iter_in]=0;
// 			// arr_sz[iter][iter_in] for storing the vram tile index
// 		}
// 	}
// }

void draw_trees_field (GAME_FEATURE_NODE_ptr feature_root,
	CAR_MAP_INFO* car_fmap_layer1, CAS_TILE_MAP* car_fmap_layer1_graphic)
{
	// This function is based on function 
	// `delete_whole_feature` (see `TONC_practice/Carcassone_game_dev_20260608/source/feature_tracking.c`)
    
	// must delete from leaf-node to root
    if(feature_root == NULL || feature_root->game_feature == END_FEATURE)
    {
        return;
    }

    // if (feature_root->parent_top_lk == NULL)
    // {
        // the corresponding child direction might not NULL
        // = search in that direction
    	draw_trees_field(feature_root->child_top_lk, 
				car_fmap_layer1, car_fmap_layer1_graphic);
    // }
    
    // if (feature_root->parent_r_lk == NULL)
    // {
        draw_trees_field(feature_root->child_r_lk,
				car_fmap_layer1, car_fmap_layer1_graphic);
    // }

    // if (feature_root->parent_bot_lk == NULL)
    // {
        draw_trees_field(feature_root->child_bot_lk,
				car_fmap_layer1, car_fmap_layer1_graphic);
    // }

    // if (feature_root->parent_l_lk == NULL)
    // {
        draw_trees_field(feature_root->child_l_lk,
				car_fmap_layer1, car_fmap_layer1_graphic);
    // }

    // draw the tree
	s32 convert_coord_field_to_ctile_x, convert_coord_field_to_ctile_y;
	s32 position_within_ctile_x, position_within_ctile_y; 
	convert_coord_field_to_ctile_x = feature_root->tx /2;
	position_within_ctile_x = feature_root->tx %2;
	convert_coord_field_to_ctile_y = feature_root->ty /2;
	position_within_ctile_y = feature_root->ty %2;
	
	s32 ctile_map_x, ctile_map_y;
	u32 graphic_idx; 
	u32 iter;
	for (iter=0; iter<CAR_TILES_MAX; iter++)
	{
		ctile_map_x = car_fmap_layer1[iter].car_map_coord % CAR_MAP_WIDTH_x;
		ctile_map_y = car_fmap_layer1[iter].car_map_coord / CAR_MAP_WIDTH_x;
		if (
			convert_coord_field_to_ctile_x == ctile_map_x
			&& convert_coord_field_to_ctile_y == ctile_map_y
		)
		{
			graphic_idx = iter;
			break;
		}
	}

	if (
		// field node coord ~ tl of ctile
		position_within_ctile_x == 0
		&& position_within_ctile_y == 0
	)
	{
		// 11 = idx of the shaded vram tile in bg1 tile collection
		// (see `TONC_practice/Carcassone_game_dev_20260608/source/tiles-bg1.s`)
		car_fmap_layer1_graphic[graphic_idx][0] = 11;
		car_fmap_layer1_graphic[graphic_idx][1] = 11;
		car_fmap_layer1_graphic[graphic_idx][3] = 11;
		car_fmap_layer1_graphic[graphic_idx][4] = 11;
	}
	else if (
		// field node coord ~ tr of ctile
		position_within_ctile_x == 1
		&& position_within_ctile_y == 0
	)
	{
		// 11 = idx of the shaded vram tile in bg1 tile collection
		// (see `TONC_practice/Carcassone_game_dev_20260608/source/tiles-bg1.s`)
		car_fmap_layer1_graphic[graphic_idx][1] = 11;
		car_fmap_layer1_graphic[graphic_idx][2] = 11;
		car_fmap_layer1_graphic[graphic_idx][4] = 11;
		car_fmap_layer1_graphic[graphic_idx][5] = 11;
	}
	else if (
		// field node coord ~ bl of ctile
		position_within_ctile_x == 0
		&& position_within_ctile_y == 1
	)
	{
		// 11 = idx of the shaded vram tile in bg1 tile collection
		// (see `TONC_practice/Carcassone_game_dev_20260608/source/tiles-bg1.s`)
		car_fmap_layer1_graphic[graphic_idx][3] = 11;
		car_fmap_layer1_graphic[graphic_idx][4] = 11;
		car_fmap_layer1_graphic[graphic_idx][6] = 11;
		car_fmap_layer1_graphic[graphic_idx][7] = 11;
	}
	else
	{
		// field node coord ~ br of ctile
		// position_within_ctile_x == 1
		// && position_within_ctile_y == 1

		// 11 = idx of the shaded vram tile in bg1 tile collection
		// (see `TONC_practice/Carcassone_game_dev_20260608/source/tiles-bg1.s`)
		car_fmap_layer1_graphic[graphic_idx][4] = 11;
		car_fmap_layer1_graphic[graphic_idx][5] = 11;
		car_fmap_layer1_graphic[graphic_idx][7] = 11;
		car_fmap_layer1_graphic[graphic_idx][8] = 11;
	}
	
    return;
}

u32 count_field_points (CAR_MAP_INFO* car_fmap_layer1, CAS_TILE_MAP* car_fmap_layer1_graphic,
						GAME_FEATURE_NODE_START* fcity_arr, u16 fcity_arr_sz)
{

	// the city node has the 2D coordinate of the carcarssonne game tile coordinate (x:0->90; y:0->90)
	u32 num_fcities=0;
	u32 encountered_fcities[20]={0};
	// 0/1 = not encounter/ encounter
	u32 iter_field;
	for (iter_field=0; iter_field< CAR_TILES_MAX; iter_field++)
	{
		// if the carcassonne game tile has the current field,
		// use that tile to search along all the finished cities, 
		// to see weather it coincides/enounters any,
		// if it does, we must mark the fcity, in order to not count it again.
		if (
			car_fmap_layer1_graphic[iter_field][0]==11
			|| car_fmap_layer1_graphic[iter_field][1]==11
			|| car_fmap_layer1_graphic[iter_field][2]==11
			|| car_fmap_layer1_graphic[iter_field][3]==11
			|| car_fmap_layer1_graphic[iter_field][4]==11
			|| car_fmap_layer1_graphic[iter_field][5]==11
			|| car_fmap_layer1_graphic[iter_field][6]==11
			|| car_fmap_layer1_graphic[iter_field][7]==11
			|| car_fmap_layer1_graphic[iter_field][8]==11
		)
		{
			s32 ctile_map_x, ctile_map_y;
			ctile_map_x = car_fmap_layer1[iter_field].car_map_coord % CAR_MAP_WIDTH_x;
			ctile_map_y = car_fmap_layer1[iter_field].car_map_coord / CAR_MAP_WIDTH_x;
			GAME_FEATURE_NODE_ptr temp_node = create_node(ctile_map_x, ctile_map_y, 0, NA_FEATURE, NA_DIR);
			GAME_FEATURE_NODE_ptr found_node_cond =NULL, found_node=NULL;
			u32 iter_fc=0;
			for (iter_fc=0; iter_fc<fcity_arr_sz; iter_fc++)
			{
				if (encountered_fcities[iter_fc]==0)
				{
					found_node_cond = node_exist_return_node(fcity_arr[iter_fc].root, temp_node, &found_node);
					// delete the temp node
					delete_node(temp_node);

					if (found_node_cond !=NULL)
					{
						// check the found node is open
						// -> compare to the field graphic
						// if overlap, set encouter[iter_fc]=1 && num_fcities+1;
						// otherwise, do nothing
							// set encouter[iter_fc]=1
						if (found_node->child_top_lk != &end_node)
						{
							if(car_fmap_layer1_graphic[iter_field][0]==11
								|| car_fmap_layer1_graphic[iter_field][1]==11
								|| car_fmap_layer1_graphic[iter_field][2]==11)
							{
								encountered_fcities[iter_fc]=1;
									// DEBUG
								car_fmap_layer1_graphic[iter_field][0]=10;
								car_fmap_layer1_graphic[iter_field][1]=10;
								car_fmap_layer1_graphic[iter_field][2]=10; 
							}
						}
						if (found_node->child_r_lk != &end_node)
						{
							if(car_fmap_layer1_graphic[iter_field][2]==11
							|| car_fmap_layer1_graphic[iter_field][5]==11
							|| car_fmap_layer1_graphic[iter_field][8]==11)
							{
								encountered_fcities[iter_fc]=1;
									// DEBUG
								car_fmap_layer1_graphic[iter_field][2]=10;
								car_fmap_layer1_graphic[iter_field][5]=10;
								car_fmap_layer1_graphic[iter_field][8]=10; 
							}
						}
						if (found_node->child_bot_lk != &end_node)
						{
							if(car_fmap_layer1_graphic[iter_field][6]==11
							|| car_fmap_layer1_graphic[iter_field][7]==11
							|| car_fmap_layer1_graphic[iter_field][8]==11)
							{
								encountered_fcities[iter_fc]=1;
									// DEBUG
								car_fmap_layer1_graphic[iter_field][6]=10;
								car_fmap_layer1_graphic[iter_field][7]=10;
								car_fmap_layer1_graphic[iter_field][8]=10; 
							}
						}
						if (found_node->child_l_lk != &end_node)
						{
							if(car_fmap_layer1_graphic[iter_field][0]==11
							|| car_fmap_layer1_graphic[iter_field][3]==11
							|| car_fmap_layer1_graphic[iter_field][6]==11)
							{
								encountered_fcities[iter_fc]=1;
									// DEBUG
								car_fmap_layer1_graphic[iter_field][0]=10;
								car_fmap_layer1_graphic[iter_field][3]=10;
								car_fmap_layer1_graphic[iter_field][6]=10; 
							}
						}
							// num_fcities+1 ?
						if (encountered_fcities[iter_fc]==1)
						{
							num_fcities = num_fcities +1;
						}
						
					}
				
				}
				
			}
				 
		}

	}
	return (num_fcities*3);

}

u32 traverse_and_count(GAME_FEATURE_NODE_ptr feature_root, DIRECTION parent_dir, GAME_FEATURES feature,
						GAME_FEATURE_NODE_ptr street_junc_tile_node_arr, u16 street_junc_tile_node_arr_sz)
{
	u32 total =0;
	DIRECTION parent_dir_info = parent_dir;
	// similar to the `delete_whole_feature`, accumulate from leaf-nodes to root-node
	// copy and modified from `delete_whole_feature`
    if(feature_root == NULL || feature_root->game_feature == END_FEATURE)
    {
        return 0;
    }

	total= total + traverse_and_count(feature_root->child_top_lk, BOT, feature, 
										street_junc_tile_node_arr, street_junc_tile_node_arr_sz);
	total= total + traverse_and_count(feature_root->child_r_lk, LEFT, feature, 
										street_junc_tile_node_arr, street_junc_tile_node_arr_sz);
	total= total + traverse_and_count(feature_root->child_bot_lk, TOP, feature, 
										street_junc_tile_node_arr, street_junc_tile_node_arr_sz);
	total= total + traverse_and_count(feature_root->child_l_lk, RIGHT, feature, 
										street_junc_tile_node_arr, street_junc_tile_node_arr_sz);

	switch (feature)
	{
		case CITY:
			{
				
				// using game tile id in the assembly file `carcas_data.s`
				/*
				Game tile ID contains emblem:
					for GTID (game tile id > 17). 
				GTID with in excel - 1 = GTID in the assembly 
				20-1
				22-1
				24-1
				26-1
				27-1
				29-1
				32-1
				*/
				if ((feature_root->car_tid == (20-1))
					|| (feature_root->car_tid == (22-1))
					|| (feature_root->car_tid == (24-1))
					|| (feature_root->car_tid == (26-1))
					|| (feature_root->car_tid == (27-1))
					|| (feature_root->car_tid == (29-1))
					|| (feature_root->car_tid == (32-1)))
				{
					// each game tile in a finished city counts as 2.
					// each game tile with emblem in a finished city counts as 4.
					total = total + 2; 
				}
				else if ( // same as street, there are city junctions, for which can be wrongly counted multiple times.
					feature_root->car_tid == 13
					|| feature_root->car_tid == 14
					|| feature_root->car_tid == 15
					|| feature_root->car_tid == 16)
				{
					u32 iter_strjuc_arr=0;
					for (iter_strjuc_arr=0; iter_strjuc_arr< street_junc_tile_node_arr_sz; iter_strjuc_arr++)
					{
						if (street_junc_tile_node_arr[iter_strjuc_arr].tx == -1)
							break;
					}

					if (iter_strjuc_arr == street_junc_tile_node_arr_sz)
					{
						// all of the possible different city junction node already registered.
						total = total+0;
					}
					else
					{
						// check whether the current city junction node already registered?
						u32 iter_exist =0;
						for (iter_exist=0; iter_exist< (iter_strjuc_arr+1); iter_exist++)
						{
							if ((street_junc_tile_node_arr[iter_exist].car_tid == feature_root->car_tid)
								&& (street_junc_tile_node_arr[iter_exist].tx == feature_root->tx)
								&& (street_junc_tile_node_arr[iter_exist].ty == feature_root->ty))
								break;
						}
						
						if (iter_exist == (iter_strjuc_arr+1))
						{
							// register the current street junction node
							street_junc_tile_node_arr[iter_strjuc_arr].car_tid = feature_root->car_tid;
							street_junc_tile_node_arr[iter_strjuc_arr].tx = feature_root->tx;
							street_junc_tile_node_arr[iter_strjuc_arr].ty = feature_root->ty;
							// count the node
							total = total+1;
						}
						else
						{
							// the current street junction node already registered
							// not count the node
							total = total+0;
						}
							
					}

				}
				else
				{
					total = total+1;
				}
				break;
			}
		case STREET:
			{				
				// if the same street junction game tile id
				// are at the same location in the same structure 
				// (due to how the street nodes are created for street junction game tile in the tracking algorithm,
				// and when street structure with these special nodes are merged), 
				// it must be acounted only 1 time.
				// By passing in the `street_junc_tiles_coord` = (-1, -1),
				// the street junc game tile at the same location will be counted only once,
				// for its first time encountered;
				// later encounter of it in the same structure is skipped,
				// due to its location already registered in `street_junc_tiles_coord`.
				/*
				Game tile id contain street junctions:
					for GTID (0< game tile id < 17)
				GTID with in excel = GTID in the assembly 
				5
				6
					for GTID (game tile id > 17)
				GTID with in excel - 1 = GTID in the assembly 
				18-1
				*/
				
				if (feature_root->car_tid == (18-1)
					|| feature_root->car_tid == 6
					|| feature_root->car_tid == 5)
				{
					u32 iter_strjuc_arr=0;
					for (iter_strjuc_arr=0; iter_strjuc_arr< street_junc_tile_node_arr_sz; iter_strjuc_arr++)
					{
						if (street_junc_tile_node_arr[iter_strjuc_arr].tx == -1)
							break;
					}

					if (iter_strjuc_arr == street_junc_tile_node_arr_sz)
					{
						// all of the possible different street junction node already registered.
						total = total+0;
					}
					else
					{
						// 	// DEBUG
						// if (iter_strjuc_arr == 0)
						// {
						// 	total = total + 10;
						// 	// 	register the current street junction node
						// 	street_junc_tile_node_arr[iter_strjuc_arr].car_tid = feature_root->car_tid;
						// 	street_junc_tile_node_arr[iter_strjuc_arr].tx = feature_root->tx;
						// 	street_junc_tile_node_arr[iter_strjuc_arr].ty = feature_root->ty;
						// }
						// else if (iter_strjuc_arr == 1) 
						// {
						// 	if ((street_junc_tile_node_arr[0].tx != feature_root->tx)
						// 		|| (street_junc_tile_node_arr[0].ty != feature_root->ty))
						// 	{
						// 		total = total + 20;
						// 	}
						// 	else if ((street_junc_tile_node_arr[0].tx == feature_root->tx)
						// 		&& (street_junc_tile_node_arr[0].ty == feature_root->ty))
						// 	{
						// 		total = total + 30;
						// 	}
						// 	else
						// 	{
						// 		total = total + 40;
						// 	}
						// }
						// else
						// {
						// 	total = total + 30;
						// }

							// RELEASE
						// check whether the current street junction node already registered?
						u32 iter_exist =0;
						for (iter_exist=0; iter_exist< (iter_strjuc_arr+1); iter_exist++)
						{
							if ((street_junc_tile_node_arr[iter_exist].car_tid == feature_root->car_tid)
								&& (street_junc_tile_node_arr[iter_exist].tx == feature_root->tx)
								&& (street_junc_tile_node_arr[iter_exist].ty == feature_root->ty))
								break;
						}
						
						if (iter_exist == (iter_strjuc_arr+1))
						{
							// register the current street junction node
							street_junc_tile_node_arr[iter_strjuc_arr].car_tid = feature_root->car_tid;
							street_junc_tile_node_arr[iter_strjuc_arr].tx = feature_root->tx;
							street_junc_tile_node_arr[iter_strjuc_arr].ty = feature_root->ty;
							// count the node
							total = total+1;
						}
						else
						{
							// the current street junction node already registered
							// not count the node
							total = total+0;
						}
							
					}

				}
				else
				{
					// each game tile in a finished/unfinished street counts as 1.
					total = total+1;
				}

				break;
			}
		default:
			{
				break;
			}
	}

    // must make sure that current node only counted once even though it has many parents, 
    // otherwise the node is counted more than once -> wrong logic.
	// Solution: only count the total points of the node from 1 parent direction.
    u32 num_parents =0;
	if (feature_root->parent_top_lk!=NULL)
	{
		num_parents= num_parents+1;
	}
	if (feature_root->parent_r_lk!=NULL)
	{
		num_parents= num_parents+1;
	}
	if (feature_root->parent_bot_lk!=NULL)
	{
		num_parents= num_parents+1;
	}
	if (feature_root->parent_l_lk!=NULL)
	{
		num_parents= num_parents+1;
	}

	switch (num_parents)
	{
		case 2:
			{
				// TR
				// TL
				// TB
				if ((feature_root->parent_top_lk!=NULL
					&& feature_root->parent_r_lk!=NULL)
					|| (feature_root->parent_top_lk!=NULL
					&& feature_root->parent_l_lk!=NULL)
					|| (feature_root->parent_top_lk!=NULL
					&& feature_root->parent_bot_lk!=NULL))
				{
					if (parent_dir_info == TOP)
					{
						return total;
					}
				}

				// RL
				// RB
				if ((feature_root->parent_r_lk!=NULL
					&& feature_root->parent_l_lk!=NULL)
					|| (feature_root->parent_r_lk!=NULL
					&& feature_root->parent_bot_lk!=NULL))
				{
					if (parent_dir_info == RIGHT)
					{
						return total;
					}
					
				}
				
				// LB
				if (feature_root->parent_l_lk!=NULL
					&& feature_root->parent_bot_lk!=NULL)
				{
					if (parent_dir_info == LEFT)
					{
						return total;
					}
				}
				return 0;
			}
		case 3:
			{
				// TRB
				// TRL
				// TBL
				if ((feature_root->parent_top_lk!=NULL
					&& feature_root->parent_r_lk!=NULL
					&& feature_root->parent_bot_lk!=NULL)
					|| (feature_root->parent_top_lk!=NULL
					&& feature_root->parent_r_lk!=NULL
					&& feature_root->parent_l_lk!=NULL)
					|| (feature_root->parent_top_lk!=NULL
					&& feature_root->parent_bot_lk!=NULL
					&& feature_root->parent_l_lk!=NULL))
				{
					if (parent_dir_info == TOP)
					{
						return total;
					}
					
				}

				// RBL
				if (feature_root->parent_r_lk!=NULL
					&& feature_root->parent_bot_lk!=NULL
					&& feature_root->parent_l_lk!=NULL)
				{
					if (parent_dir_info == RIGHT)
					{
						return total;
					}
					
				}

				return 0;
			}
		case 4:
			{
				// TRBL
				if (parent_dir_info == TOP)
				{
					return total;
				}

				return 0;
			}
		default:
			{
				return total;
			}
			
	}

}

u32 count_newly_fcity_fstreet_points (GAME_FEATURE_NODE_START* game_f_array, u16 game_f_array_sz,
								u8* encountered_array, GAME_FEATURES array_feature)
{
	
	// This function closely related to function `report_num_game_features`.

	// `encountered_array`: each element 0 = not encountered, 1 = encountered
	// `encountered_array` must have the same size as the `game_f_array`
	u32 total=0;
	u32 iter=0;
	for(iter=0; iter < game_f_array_sz; iter++)
	{
		if (encountered_array[iter]==0
			&& game_f_array[iter].root!=NULL)
		{
			// u32 traverse_and_count(GAME_FEATURE_NODE_ptr feature_root, DIRECTION parent_dir, GAME_FEATURES feature)
			DIRECTION pdir = NA_DIR;
			GAME_FEATURE_NODE encountered_strjucs_arr[6]=
			{
				{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
				{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
				{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
				{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
				{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
				{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}
			};
			total = total + traverse_and_count(game_f_array[iter].root, pdir, array_feature,
												encountered_strjucs_arr, 6);
			encountered_array[iter]=1; 
		}
	}
	
	return total;
}

void delete_array_finished_structures (GAME_FEATURE_NODE_START* game_f_array, u16 game_f_array_sz)
{
	u32 iter=0;
	for (iter=0; iter< game_f_array_sz; iter++)
	{
		if (game_f_array[iter].root!=NULL)
		{
			// GAME_FEATURE_NODE_ptr delete_whole_feature (GAME_FEATURE_NODE_ptr feature_root);
			game_f_array[iter].root=delete_whole_feature(game_f_array[iter].root);
		}
	
	}
	return;
}

void init_array (u8* array, u16 array_sz)
{
	u32 iter =0;
	for (iter=0; iter< array_sz; iter++)
	{
		array[iter]=0;
	}
	return;
}

// combine mmVBlank and mmFrame
void sound_funcs ()
{
	mmVBlank();

	mmFrame();
}

IWRAM_CODE void isr_master();

// === 
// 0. MAIN GAME LOOP
// ===
void game_loop()
{
	// ===
	// MUSIC
	// ===
	// initialise maxmod with soundbank and 8 channels
    mmInitDefault( (mm_addr)soundbank_bin, 8 );

	// Start playing module
	mmSetModuleVolume(256);
	mmStart( MOD_CARCASSONNE, MM_PLAY_LOOP );

	// SFXs
	mm_sound_effect sfx_gain_pnts = {
		{ SFX_POINTS } ,			// id
		(int)(1.0f * (1<<10)),	// rate
		0,		// handle
		255,	// volume
		0,		// panning
	};

	mm_sound_effect sfx_invalid_tile = {
		{ SFX_ERROR } ,			// id
		(int)(1.0f * (1<<10)),	// rate
		0,		// handle
		255,	// volume
		0,		// panning
	};

	mm_sound_effect sfx_tile_down = {
		{ SFX_BUILD } ,			// id
		(int)(1.0f * (1<<10)),	// rate
		0,		// handle
		255,	// volume
		0,		// panning
	};

	mm_sound_effect sfx_cur_rot = {
		{ SFX_BACK } ,			// id
		(int)(1.0f * (1<<10)),	// rate
		0,		// handle
		255,	// volume
		0,		// panning
	};

	mm_sound_effect sfx_cur_mv = {
		{ SFX_CURSOR } ,			// id
		(int)(1.0f * (1<<10)),	// rate
		0,		// handle
		255,	// volume
		0,		// panning
	};

	mm_sound_effect sfx_meep_down = {
		{ SFX_MEEBLE } ,			// id
		(int)(1.0f * (1<<10)),	// rate
		0,		// handle
		255,	// volume
		255,	// panning
	};

	// === 
	// POINT COUNT 
	// ===
	// === reg, bg 1
	// BG_POINT prev_bg1_pt;
	AFF_SRC_EX asx_prev;
	BG_POINT bg1_pt_prev;
	// (virtual/conceptual) carcassonne map - upper layer
	
	CAR_MAP_INFO carcassonne_full_map_layer1[CAR_TILES_MAX];
	init_map_info (carcassonne_full_map_layer1);
	CAS_TILE_MAP carcassonne_full_map_layer1_graphic[CAR_TILES_MAX];
	init_graphic_arrays(carcassonne_full_map_layer1_graphic, CAR_TILES_MAX);
		// carcassonne_map_field_for_points used to count field points
	CAS_TILE_MAP carcassonne_map_field_for_points[CAR_TILES_MAX];
	init_graphic_arrays(carcassonne_map_field_for_points, CAR_TILES_MAX);
	CAS_TILE_MAP carcassonne_full_map_layer1_graphic_meeple[CAR_TILES_MAX];
	init_graphic_arrays(carcassonne_full_map_layer1_graphic_meeple, CAR_TILES_MAX);
	int cur_drawn_field_idx = 0;
	u32 prev_drawn_field=0;
	u32 field_points =0, prev_field_points =0;
	u32 fcity_points=0, fstr_points=0;
	u32 ufcity_points=0, ufstr_points=0;
	// player
	PLAYER players[1];
	init_players(players, 1);
	// players[0].cur_meeple = 0;
	// players[0].points = 0;
	// players[0].remained_meeple = 7;
	s32 idx_just_fcity[4] = {
			[0]= -1,
			[1]= -1,
			[2]= -1,
			[3]= -1
		};
	s32 idx_just_fstrs[4] = {
			[0]= -1,
			[1]= -1,
			[2]= -1,
			[3]= -1
		};
	// DEBUG
	u32 player_uf_points = 0, player_field_points = 0, player_uch = 0;
	DIRECTION debug_meeple_dir = NA_DIR;
	u16 debug_num_fds = 0, debug_node_idx_link_meeple = 0;
	bool debug_meeple_fin = false, debug_meeple_ufin = false, debug_meeple_field= false;
	bool debug_invalid_node = false, debug_invalid_no_root=false, debug_invalid_another_meeple=false;
	COORD_2D debug_meeples_pos;



	// === 
	// FEATURE REPORT 
	// 3. variables/flags to report found features 
	// IMPORTANT: In carcassonne, maximum 4 indepdent features of the same type (city/ street/ field) can exist.
	// ===
	u16 city_idx = 0, str_idx= 1;
	u16 amount_type_features_percatile_sz=2;
	u16 amount_type_features_percatile[amount_type_features_percatile_sz];
	amount_type_features_percatile[city_idx]=0;
	amount_type_features_percatile[str_idx]=0;
		// amount_type_features_percatile[0]: CITY
		// amount_type_features_percatile[1]: STREET
	u16 feature_end_open_flgs_width = 10;
	u16 feature_flgs_size = 20, prev_feature_flgs_size=8;
	u16 feature_end_open_flgs[feature_flgs_size], prev_feature_end_open_flgs[prev_feature_flgs_size];
		// 0xffff = no info
		// 0xTRBL; 1=end, 0=open
		// for example, 0x0000 = all sides are open; 0x1010= only T and B are open
		// feature_end_open_flgs is 2D array, index as row*width+col
		// feature_end_open_flgs[0][10] = feature_end_open_flgs[0*feature_end_open_flgs_width + i] (i=0..9) : CITY
		// feature_end_open_flgs[1][10] = feature_end_open_flgs[0*feature_end_open_flgs_width + i] (i=0..9) : STREET
		// feature_flgs_size = number feature type (i.e CITY, STREET) * feature_end_open_flgs_width
	init_feature_flgs(feature_end_open_flgs, feature_flgs_size);
	init_feature_flgs(prev_feature_end_open_flgs, prev_feature_flgs_size);

	// tracking features in game
		// CITY
	u16 track_game_cities_sz= 20;
	GAME_FEATURE_NODE_START track_game_cities[track_game_cities_sz];
	GAME_FEATURE_NODE_START track_game_fcities[track_game_cities_sz];
	init_features_per_tilemap(track_game_cities, track_game_cities_sz);
	u8 encountered_fcities[20] = {0}, encountered_ufcities[20] = {0};
	init_features_per_tilemap(track_game_fcities, track_game_cities_sz);
	u16 track_game_city_nodes_sz= 10;
	GAME_FEATURE_NODE_ptr track_game_city_nodes[track_game_city_nodes_sz];
	init_cartilemap_node_array(track_game_city_nodes,track_game_city_nodes_sz);
	u32 num_game_cities=0, prev_num_game_cities=0;
	u32 num_game_fcities=0, prev_num_game_fcities=0;

		// STREET
	u16 track_game_strs_sz= 30, track_game_fstrs_sz=30;
	GAME_FEATURE_NODE_START track_game_strs[track_game_strs_sz];
	GAME_FEATURE_NODE_START track_game_fstrs[track_game_fstrs_sz];
	init_features_per_tilemap(track_game_strs, track_game_strs_sz);
	u8 encountered_fstrs[30]= {0}, encountered_ufstrs[30] = {0};
	init_features_per_tilemap(track_game_fstrs, track_game_fstrs_sz);
	u16 track_game_str_nodes_sz= 10;
	GAME_FEATURE_NODE_ptr track_game_str_nodes[track_game_str_nodes_sz];
	init_cartilemap_node_array(track_game_str_nodes,track_game_str_nodes_sz);
	u32 num_game_strs=0, prev_num_game_strs=0;
	u32 num_game_fstrs=0, prev_num_game_fstrs=0;

		// FIELD
	u16 track_game_field_sz= 40;
	GAME_FEATURE_NODE_START track_game_fds[track_game_field_sz];
	init_features_per_tilemap(track_game_fds, track_game_field_sz);
	u32 num_game_fds=0, prev_num_game_fds=0;
	u32 num_game_ffds=0, prev_num_game_ffds=0;

	// === Carcassonne data
	int car_cat_track[32] = {0};
	#if DEBUG
		int carcassonne_number_of_tiles = 60;
	#else
		int carcassonne_number_of_tiles = 0; // assume 72 carcasonne tiles
	#endif
		// (virtual/conceptual) carcassonne map
	// graphical stored tiles in VRAM.
	CAR_MAP_INFO carcassonne_full_map[CAR_TILES_MAX];
	init_map_info (carcassonne_full_map);
		// carcassonne tracking position
	COORD_2D prev_ctile_coord;


	// === aff bg
	AFF_SRC_EX asx=
	{
		INIT_BG_X_OFF<<8, INIT_BG_Y_OFF<<8,			// Map coords.
		0, 0,				// Screen coords.
		0x0100, 0x0100, 0		// Scales (= x1) and angle (= 0 degree).
	};

	// ==== obj
	// set the inital position of the cursor sprite
	int x= INIT_OBJ_X, y= INIT_OBJ_Y; // [pixel] 

	u32 tid= 0, pb= 0;		// tile id, pal-bank

	OBJ_ATTR *cursor= &obj_buffer[0];
	obj_set_attr(cursor, 
		ATTR0_SQUARE | ATTR0_8BPP,				// Square, regular sprite
												// & 8bpp
		ATTR1_SIZE_32,							// 32x32p, = 4x4 Tile
		// the object priority is zero
		ATTR2_ID(tid));				// tile 0 = base tile of the sprite
									// tile 0 = &tile_mem[4][0]

	// set the starting position of the obj
	// x,y [pixel] = position of the top-left pixel of the obj
	obj_set_pos(cursor, x, y);

	// === enable a timer
	REG_TM2D =  -0x0667; // 100 ms = -0x0667, 1s = -0x4009
	REG_TM2CNT= TM_ENABLE | TM_FREQ_1024; 
	// 1 period = 1024 default clock cycle
	// = 1024 * (1/16.78 Mhz) = 61 us 
	// timer 2 overflows -> re-start at the value set by REG_TM2D. in cascade, it enables the timer 3 to tick.
	// timer overflows at 0xFFFF.
	// set REG_TM2D = -n = starting value of timer 2 @ 0x10000 -n (two complement)

	// tick every ~ (n (in decimal) * 61us * 1000) ms
	REG_TM3CNT=  TM_ENABLE | TM_CASCADE; 
	
	u32 sec = -1;

	// ==== render bg
	COORD_2D sae_prev;

	while(1)
	{
		VBlankIntrWait(); // check at the end of each frame
		key_poll();

		//====
		// POINT COUNT
		//====
		// === BG 1, info
		SCR_ENTRY *pse_1= bg1_map;

		// === obj
		u16 obj_x_coord, obj_y_coord; // in unit [pixel]
		int obj_x_min=INIT_OBJ_X, obj_x_max=INIT_OBJ_X + 2*8, // 2 tiles * 8 pixel per tile 
			obj_y_min=INIT_OBJ_Y, obj_y_max=INIT_OBJ_Y + 2*8;

		// === BG 2, aff
		SCR_ENTRY *pse= bg2_map;
		s32 se_curr;
		s32 sae_curr;
		// int scr_x_offset = 0, scr_y_offset =0;
		int bg_x_offset = 0, bg_y_offset =0;

		// === FUNCS/ ACTIONS
		// get the cursor (object) position (using Tonc BF_GET())
		obj_x_coord = BFN_GET(cursor->attr1, ATTR1_X);
		obj_y_coord = BFN_GET(cursor->attr0, ATTR0_Y);
		// calculate the Se_index, map size 32x32t
		// >> 3: divided by 8 to convert to unit [tile]
		//							 * 32 = width of the map size in unit [tile]	
		s32 sae_curr_x = (obj_x_coord + (bgaff.dx >> 8)) >>3;
		s32 sae_curr_y = (obj_y_coord+ (bgaff.dy >> 8)) >> 3;
		s32 sae_x_before_meeple_decision, sae_y_before_meeple_decision;


		if (REG_TM3D != sec)
		{
			sec = REG_TM3D;

			sae_prev.x = sae_curr_x;
			sae_prev.y = sae_curr_y;

			if (current_game_state == MEEPLE_DECISION)
			{
				// == OBJ, moving relative to the screen = screen is static
				// left/right
				x += 8*key_tri_horz(); // [pixel]
				// move up/down
				y += 8*key_tri_vert(); // [pixel]
				if (x > obj_x_max)
				{
					x = obj_x_max;
				}
				if (x < obj_x_min)
				{
					x = obj_x_min;
				}
				if (y > obj_y_max)
				{
					y = obj_y_max;
				}
				if (y < obj_y_min)
				{
					y = obj_y_min;
				}
				obj_set_pos(cursor, x, y);
				// BG MUST BE STATIC

				// sfx
				if ((key_tri_horz() != 0)
					|| (key_tri_vert() != 0))
				{
					mmEffectEx(&sfx_cur_mv);
				}

			}

			
			if (current_game_state == PUT_DOWN_TILE | current_game_state == END | current_game_state == MEEPLE_EXPLORE)
			{
				// === allow bg rolling, sprite static
				x += 0; // 24*key_tri_horz(); // [pixel]
				// move up/down
				y += 0; // 24*key_tri_vert(); // [pixel]
				obj_set_pos(cursor, x, y);
				
				// == BG rolling, i am moving the map, the screen/camera is static
				asx.tex_x += (24*key_tri_horz()) << 8;
				asx.tex_y += (24*key_tri_vert()) << 8;

				// == SCR rolling, i am moving the screen, the map is static
				// scr_x_offset = 24*key_tri_horz();  // [pixel]
				// scr_y_offset = 24*key_tri_vert(); 
				// asx.scr_x += (scr_x_offset); // converted to unit [pixel] for REG_BGX
				// asx.scr_y += (scr_y_offset); // converted to unit [pixel] for REG_BGY

				bg_rotscale_ex(&bgaff, &asx);
				REG_BG_AFFINE[2]= bgaff;

				// === BG 1, info rolling
				bg1_pt.x += (24*key_tri_horz());
				bg1_pt.y += (24*key_tri_vert());
				REG_BG_OFS[1]=bg1_pt;

				// sfx
				if ((key_tri_horz() != 0)
					|| (key_tri_vert() != 0))
				{
					mmEffectEx(&sfx_cur_mv);
				}
				

			}

			// get the cursor (object) position (using Tonc BF_GET())
			obj_x_coord = BFN_GET(cursor->attr1, ATTR1_X);
			obj_y_coord = BFN_GET(cursor->attr0, ATTR0_Y);
			// calculate the Se_index
			// >> 3: divided by 8 to convert to unit [tile]
			//							 * 32 = width of the map size in unit [tile]	
			sae_curr_x = (obj_x_coord + (bgaff.dx >> 8)) >>3;
			sae_curr_y = (obj_y_coord+ (bgaff.dy >> 8)) >> 3;
			// sae_curr = sae_curr_y*map_width_unit_tile + sae_curr_x;
			// se_curr = sae_curr >> 1;
		}


		bool tst_mvflag, tst_updflg;
		COORD_2D tst_start_ct, tst_end_ct, tst_rd_tid;
		// RENDERING AT THE BEGINNING OF EACH FRAME ===
		// render_bg_v2(sae_prev.x, sae_prev.y, sae_curr_x, sae_curr_y, carcassonne_full_map, pse, 
		// 	&tst_mvflag, &tst_updflg, &tst_start_ct, &tst_end_ct, &tst_rd_tid);
		if (current_game_state == MEEPLE_EXPLORE || current_game_state == END)
		{
			render_bg_v2(sae_prev.x, sae_prev.y, sae_curr_x, sae_curr_y, 
			carcassonne_full_map, pse,
			carcassonne_full_map_layer1, pse_1, carcassonne_full_map_layer1_graphic,
			&tst_mvflag, &tst_updflg, &tst_start_ct, &tst_end_ct, &tst_rd_tid);
		}
		else
		{
			render_bg_v2(sae_prev.x, sae_prev.y, sae_curr_x, sae_curr_y, 
			carcassonne_full_map, pse,
			carcassonne_full_map_layer1, pse_1, carcassonne_full_map_layer1_graphic_meeple,
			&tst_mvflag, &tst_updflg, &tst_start_ct, &tst_end_ct, &tst_rd_tid);
		}
		
		// FINTE-STATE GAME LOOP START ===
		int cas_r, cas_col;
		int rand_cat, rand_cat_min, rand_cat_max, rand_cat_id;
		
		// game start
		if (current_game_state == START)
		{
			int se_idx = 0, sea_idx = 0;
			COORD_2D tile_wrap_coord;	
			// put down the starter tile
			for (cas_r = 0; cas_r < 3; cas_r++)
			{
				for (cas_col=0; cas_col<3; cas_col++)
				{
					tile_wrap_coord.x = sae_curr_x + cas_col;
					tile_wrap_coord.y = sae_curr_y + cas_r;
					wrapping_tile_coord(&tile_wrap_coord);
					sea_idx = tile_wrap_coord.y*map_width_unit_tile + tile_wrap_coord.x; 
					se_idx = sea_idx >> 1;
					if (sea_idx % 2 == 0)
					{
						// write to lower 8-bit of pse, preseve the higher 8-bit of pse
						//														0 = CARCASONNE CAT 0 = STARTER TILE
						pse[se_idx] = (pse[se_idx] & 0xFF00) | ((cas_tile_map_id[0][cas_r*3 + cas_col]+CAR_TILE_OFFSET_IN_VRAM) & 0x00FF);
					}
					else
					{
						// write higer 8-bit of pse, preserve the lower 8 bit of pse
						pse[se_idx] = (pse[se_idx] & 0x00FF) | (((cas_tile_map_id[0][cas_r*3 + cas_col]+CAR_TILE_OFFSET_IN_VRAM)<<8)  & 0xFF00);
					}
				}
			}

			// game state is allowed to change only when the tile is put down
			carcassonne_number_of_tiles = carcassonne_number_of_tiles +1;
			car_cat_track[0] = car_cat_track[0] + 1; 
			// save to the conceptual carmap
			COORD_2D car_coord;
			map_tile_to_ctile(sae_curr_x, sae_curr_y, &car_coord.x, &car_coord.y);
			carcassonne_full_map[carcassonne_number_of_tiles-1].car_tid = 0;
			carcassonne_full_map[carcassonne_number_of_tiles-1].car_map_coord = car_coord.y*CAR_MAP_WIDTH_x + car_coord.x;
			current_game_state = GET_TILE;
			// current_game_state = MEEPLE_START;

			prev_ctile_coord.x = car_coord.x;
			prev_ctile_coord.y = car_coord.y;
			
			// ===
			// TRACK GAME FEATURE
			// ===
				// CITY
			init_feature_flgs(feature_end_open_flgs, feature_flgs_size);
			feature_end_open_flgs[city_idx*feature_end_open_flgs_width+0]=0x0111;
			// void create_cartilemap_node (u16* flag_array, u16 flag_array_size_width, u16 feature_type_idx,
			// 				GAME_FEATURES cartilemap_id, COORD_2D cartilemap_coord,
			// 				GAME_FEATURE_NODE_ptr* cartilemap_node_array, u16 cartilemap_node_array_sz)
			create_cartilemap_node(feature_end_open_flgs, feature_end_open_flgs_width, city_idx,
									0, car_coord, 
									track_game_city_nodes, track_game_city_nodes_sz);
			// void insert_nodes_into_existent_ftrs (GAME_FEATURE_NODE_START* ftr_game_array, u16 ftr_game_array_sz, 
			// 							GAME_FEATURE_NODE_ptr* new_nodes_array, u16 new_node_array_sz)

			insert_nodes_into_existent_ftrs(track_game_cities, track_game_cities_sz,
											track_game_city_nodes, track_game_city_nodes_sz);
			// void check_all_merge_possibilities (GAME_FEATURE_NODE_START* ftr_game_array, u16 ftr_game_array_size)
			check_all_merge_possibilities(track_game_cities, track_game_cities_sz);
			// void report_num_game_features (GAME_FEATURE_NODE_START* game_uf_array, u16 game_uf_array_sz, u32* result)
			report_num_game_features(track_game_cities, track_game_cities_sz,
								track_game_fcities,  track_game_cities_sz,
								&num_game_cities, &num_game_fcities);

				// STREET
			feature_end_open_flgs[str_idx*feature_end_open_flgs_width+0]=0x1010;
			// void create_cartilemap_node (u16* flag_array, u16 flag_array_size_width, u16 feature_type_idx,
			// 				GAME_FEATURES cartilemap_id, COORD_2D cartilemap_coord,
			// 				GAME_FEATURE_NODE_ptr* cartilemap_node_array, u16 cartilemap_node_array_sz)
			create_cartilemap_node(feature_end_open_flgs, feature_end_open_flgs_width, str_idx,
									0, car_coord, 
									track_game_str_nodes, track_game_str_nodes_sz);
			// void insert_nodes_into_existent_ftrs (GAME_FEATURE_NODE_START* ftr_game_array, u16 ftr_game_array_sz, 
			// 							GAME_FEATURE_NODE_ptr* new_nodes_array, u16 new_node_array_sz)
			insert_nodes_into_existent_ftrs(track_game_strs, track_game_strs_sz,
											track_game_str_nodes, track_game_str_nodes_sz);
			// void check_all_merge_possibilities (GAME_FEATURE_NODE_START* ftr_game_array, u16 ftr_game_array_size)
			check_all_merge_possibilities(track_game_strs, track_game_strs_sz);
			// void report_num_game_features (GAME_FEATURE_NODE_START* game_uf_array, u16 game_uf_array_sz, u32* result)
			report_num_game_features(track_game_strs, track_game_strs_sz,
								track_game_fstrs, track_game_fstrs_sz, 
								&num_game_strs, &num_game_fstrs);
			
				// FIELDs
			// void track_fields_game (GAME_FEATURE_NODE_START* field_feature_array, u16 field_feature_array_sz,
			// 				unsigned short *cur_car_tile_map_asm_id, COORD_2D curr_tile_coord_wo_wrap)
			COORD_2D cur_tile_wo_wrap_coord;
			cur_tile_wo_wrap_coord.x = sae_curr_x;
			cur_tile_wo_wrap_coord.y = sae_curr_y;
			track_fields_game(track_game_fds, track_game_field_sz,
								cas_tile_map_id[0], cur_tile_wo_wrap_coord);
			report_num_game_features(track_game_fds, track_game_field_sz,
								NULL,  1,
								&num_game_fds, &num_game_ffds);
			
			//====
			// POINT COUNT
			//====
				// FIELD
			// draw something on the bg1
			for (cas_r = 0; cas_r < 3; cas_r++)
			{
				for (cas_col=0; cas_col<3; cas_col++)
				{
					tile_wrap_coord.x = sae_curr_x + cas_col;
					tile_wrap_coord.y = sae_curr_y + cas_r;
					wrapping_tile_coord(&tile_wrap_coord);
					se_idx = map_to_reg_se_index(tile_wrap_coord.x, tile_wrap_coord.y, bg1_width_unit_tile); 
					pse_1[se_idx] = bg1_tile_map_id[0][cas_r*3 + cas_col];
					// save the dynamic graphical ctile of bg1
					carcassonne_full_map_layer1_graphic[carcassonne_number_of_tiles-1][cas_r*3 + cas_col]= bg1_tile_map_id[0][cas_r*3 + cas_col];
				}
			}
			// save to the conceptual carmap upper layer
			carcassonne_full_map_layer1[carcassonne_number_of_tiles-1].car_tid = carcassonne_number_of_tiles-1;
			// because the graphical information is stored dynamically in `carcassonne_full_map_layer1_graphic`,
			// so index into `carcassonne_full_map_layer1_graphic` gives the information to draw the ctile.
			carcassonne_full_map_layer1[carcassonne_number_of_tiles-1].car_map_coord = car_coord.y*CAR_MAP_WIDTH_x + car_coord.x;
				
				//CITY
			// u32 count_newly_fcity_fstreet_points (GAME_FEATURE_NODE_START* game_f_array, u16 game_f_array_sz,
			// 					u8* encountered_array, GAME_FEATURES array_feature)
			fcity_points = fcity_points 
							+ 2*count_newly_fcity_fstreet_points(track_game_fcities, track_game_cities_sz,
																encountered_fcities, CITY);
				//STREET
			fstr_points = fstr_points
							+ count_newly_fcity_fstreet_points(track_game_fstrs, track_game_fstrs_sz,
																encountered_fstrs, STREET);
			
			// void delete_array_finished_structures (GAME_FEATURE_NODE_START* game_f_array, u16 game_f_array_sz)
			// delete_array_finished_structures(track_game_fstrs, track_game_fstrs_sz);
			// init_array(encountered_fstrs, track_game_fstrs_sz);
		
			 
		}

		// allow to get a tile, only if there is still carcassonne tiles to take
		if (current_game_state == GET_TILE && carcassonne_number_of_tiles < CAR_TILES_MAX)
		{
			// update the palette according to Se_index
			// use the tonc `qran_range` to generate the
			// random Carcassonne category.
			rand_cat = qran_range(0, CAR_CAT);
			rand_cat_id = rand_cat;
				// generate another carcasonne category, if the generated category is out of tiles.
			while(car_cat_track[rand_cat_id] == car_cat_max[rand_cat_id])
			{
				rand_cat = qran_range(0, CAR_CAT);
				rand_cat_id = rand_cat;
			}
			// real Carcassonne Tile ID
			rand_cat = rand_cat << 2;
			rand_cat_min = rand_cat;
			rand_cat_max = rand_cat + 3;

			// load the cas graphics into the cas_tile_buffer = buffer of the cursor
			for (cas_r = 0; cas_r < 3; cas_r++)
			{
				for (cas_col=0; cas_col<3; cas_col++)
				{
					unsigned short tile_vram_id = cas_tile_map_id[rand_cat][cas_r*3 + cas_col] + CAR_TILE_OFFSET_IN_VRAM;
					//=== 
					// cursor boject 
					// ====
					//				  CBB TILE_index	
					memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
						&elem_cas_tile_set[tile_vram_id], 
						16 // 1 DTILE = 16 x u32
						);
					
				}
			}

			// ==== 
			// change to a new game state 
			// ====
			current_game_state = PUT_DOWN_TILE;

			// ==== 
			// FEATURE REPORT
			// 1. at the moment, no need to store just report -> must delete the feature.
			// ====
				// void feature_report_per_cartilemap_implementation (u16* feature_flag_array, u16 feature_flag_array_sz,
				// 									unsigned short *cur_car_tile_map_asm_id
				// 									)
			init_feature_flgs(feature_end_open_flgs, feature_flgs_size);
			feature_report_per_cartilemap_implementation(feature_end_open_flgs, feature_end_open_flgs_width,
														 cas_tile_map_id[rand_cat]);
				// void report_amount_features_per_cartilemap (u16* flag_array, u16 flag_array_size, u16* result, u16 result_sz)
			report_amount_features_per_cartilemap(feature_end_open_flgs, feature_flgs_size, amount_type_features_percatile, amount_type_features_percatile_sz);
		};
		

		// put allow to draw/putdown a tile
		if(current_game_state == PUT_DOWN_TILE && carcassonne_number_of_tiles < CAR_TILES_MAX)
			{
				int se_idx = 0, sea_idx = 0;
				int cur_se_tid;
				if (key_hit(KEY_A))
				// allow to put down the drawn tile + with conditions
				{
					// pse[se_curr] = 2 SAE at once = the current one and the one adjacent to it
					// , because SAE is 8-bit, while pse[se_curr] is 16-bit.
					COORD_2D tile_wrap_coord;
					tile_wrap_coord.x = sae_curr_x;
					tile_wrap_coord.y = sae_curr_y;
					wrapping_tile_coord(&tile_wrap_coord);
					sae_curr = tile_wrap_coord.y * map_width_unit_tile + tile_wrap_coord.x;
					se_curr = sae_curr >>1;
					if (sae_curr % 2 == 0)
					{
						// lower 8-bit of pse
						cur_se_tid = pse[se_curr] & 0x00FF;
					}
					else
					{
						// higer 8-bit of pse
						cur_se_tid = pse[se_curr] & 0xFF00;
					}
					
					// Tile allowed to be put down if the back ground is empty, and its the first carcas tile
					if (cur_se_tid == 0)
					{

						// must be adjacent to another tile, and match its edge
						//    MSB                      LSB
						// 0x ADL_ML_ADR_MR_ADB_MB_ADT_MT : cnd_flg
						// ADx: adjacent @ x (x: Top, Bottom, Right, Left)
						// Mx: match @ x
						// 1 = match/ adj; 0 = not match/ not adj
						// 0x 0000_CL_CR_CB_CT: cnd_chk
						// Cx: check @ condition x = ADx == 1 & Mx == 1 
						// 1 = valid; 0 = not valid
						// => the condition for not first carcassonne tile to be put down
						// cnd_flg != 0 && cnd_chk == 0x00001111 == 15
						int cnd_flg = 0x00000000, cnd_chk = 0x00000000;
						
						// check AdT and MT => CT
						COORD_2D sae_indx_top_coord;
						sae_indx_top_coord.x = sae_curr_x;
						sae_indx_top_coord.y = sae_curr_y -1;
						wrapping_tile_coord(&sae_indx_top_coord);
						int sea_indx_top = sae_indx_top_coord.y*map_width_unit_tile + sae_indx_top_coord.x;
						int se_indx_top = sea_indx_top >> 1;
						unsigned short sae_tid_top;
						int lower_or_higher;
						lower_or_higher = sea_indx_top % 2; 
						if (lower_or_higher == 0)
						{
							// extract lower 8-bit of pse
							sae_tid_top = pse[se_indx_top] & 0x00FF;
						}
						else
						{
							// extract higher 8-bit of pse
							sae_tid_top = (pse[se_indx_top] & 0xFF00) >> 8;
						}
						if (sae_tid_top != 0 )
						{
							cnd_flg = cnd_flg | 0x00000010;
								// - middle top tile of obj
								// - middle tile of bg
							COORD_2D sae_indx_top_next_coord;
							sae_indx_top_next_coord.x = sae_indx_top_coord.x +1;
							sae_indx_top_next_coord.y = sae_indx_top_coord.y;
							wrapping_tile_coord(&sae_indx_top_next_coord);
							int sea_indx_top_next = sae_indx_top_next_coord.y*map_width_unit_tile + sae_indx_top_next_coord.x;
							int se_indx_top_next = sea_indx_top_next >> 1;
							unsigned short sae_tid_top_next;
							lower_or_higher = sea_indx_top_next % 2;
							if (lower_or_higher == 0)
							{
								// extract lower 8-bit of pse
								sae_tid_top_next = pse[se_indx_top_next] & 0x00FF;
							}
							else
							{
								// extract lower 8-bit of pse
								sae_tid_top_next = (pse[se_indx_top_next] & 0xFF00) >> 8;
							}
						
							if ((cas_tile_map_id[rand_cat][0*3 + 1]+CAR_TILE_OFFSET_IN_VRAM) == sae_tid_top_next)
							{
								cnd_chk = cnd_chk | 0x00000001;
							}  
							else
							{
								// CARCAS TID 24 (garden) == CARCAS TID 0 (green) [index in carcas_data.s file]
								// CARCAS TID 26 (garden) == CARCAS TID 2 (green) [index in tiles-carcas_v20260329.s file / VRAM]
								if ((sae_tid_top_next == 26 && cas_tile_map_id[rand_cat][0*3 + 1] == 0) 
									|| (sae_tid_top_next == 2 && cas_tile_map_id[rand_cat][0*3 + 1] == 24))
								{
									cnd_chk = cnd_chk | 0x00000001;
								} 
							}
		
						}
						else // no top adjacent
						{
							cnd_chk = cnd_chk | 0x00000001;
						}

						// check AdB and MB => CB
						COORD_2D sae_indx_bot_coord;
						sae_indx_bot_coord.x = sae_curr_x;
						sae_indx_bot_coord.y = sae_curr_y +3;
						wrapping_tile_coord(&sae_indx_bot_coord);
						int sae_indx_bot = sae_indx_bot_coord.y*map_width_unit_tile + sae_indx_bot_coord.x;
						int se_indx_bot = sae_indx_bot >> 1;
						lower_or_higher = sae_indx_bot % 2;
						unsigned short sae_tid_bot;
						if (lower_or_higher == 0)
						{
							// extract lower 8-bit of pse
							sae_tid_bot = pse[se_indx_bot] & 0x00FF;
						}
						else
						{
							// extract higher 8-bit of pse
							sae_tid_bot = (pse[se_indx_bot] & 0xFF00) >> 8;
						}
						if (sae_tid_bot != 0 )
						{
							cnd_flg = cnd_flg | 0x00001000;
								// - middle bot tile of obj
								// - middle tile of bg
							COORD_2D sae_indx_bot_next_coord;
							sae_indx_bot_next_coord.x = sae_indx_bot_coord.x +1;
							sae_indx_bot_next_coord.y = sae_indx_bot_coord.y;
							wrapping_tile_coord(&sae_indx_bot_next_coord);
							int sea_indx_bot_next = sae_indx_bot_next_coord.y*map_width_unit_tile + sae_indx_bot_next_coord.x;
							int se_indx_bot_next = sea_indx_bot_next >> 1;
							unsigned short sae_tid_bot_next;
							lower_or_higher = sea_indx_bot_next % 2;
							if (lower_or_higher == 0)
							{
								// extract lower 8-bit of pse
								sae_tid_bot_next = pse[se_indx_bot_next] & 0x00FF;
							}
							else
							{
								// extract lower 8-bit of pse
								sae_tid_bot_next = (pse[se_indx_bot_next] & 0xFF00) >> 8;
							}

							if ((cas_tile_map_id[rand_cat][2*3 + 1]+CAR_TILE_OFFSET_IN_VRAM) == sae_tid_bot_next)
							{
								cnd_chk = cnd_chk | 0x00000010;
							}
							else
							{
								// CARCAS TID 24 (garden) == CARCAS TID 0 (green) [index in carcas_data.s file]
								// CARCAS TID 26 (garden) == CARCAS TID 2 (green) [index in tiles-carcas_v20260329.s file / VRAM]
								if ((sae_tid_bot_next == 26 && cas_tile_map_id[rand_cat][2*3 + 1] == 0) 
									|| (sae_tid_bot_next == 2 && cas_tile_map_id[rand_cat][2*3 + 1] == 24))
								{
									cnd_chk = cnd_chk | 0x00000010;
								} 
							}  
						}
						else // no bot adjacent
						{
							cnd_chk = cnd_chk | 0x00000010;
						}

						// check AdR and MR => CR
						COORD_2D sae_indx_r_coord;
						sae_indx_r_coord.x = sae_curr_x +3;
						sae_indx_r_coord.y = sae_curr_y;
						wrapping_tile_coord(&sae_indx_r_coord);
						int sae_indx_r = sae_indx_r_coord.y*map_width_unit_tile + sae_indx_r_coord.x;
						int se_indx_r = sae_indx_r >> 1;
						lower_or_higher = sae_indx_r % 2;
						unsigned short sae_tid_r;
						if (lower_or_higher == 0)
						{
							// extract lower 8-bit of pse
							sae_tid_r = pse[se_indx_r] & 0x00FF;
						}
						else
						{
							// extract higher 8-bit of pse
							sae_tid_r = (pse[se_indx_r] & 0xFF00) >> 8;
						}
						if (sae_tid_r != 0 )
						{
							cnd_flg = cnd_flg | 0x00100000;
						
							//	miidle r tiles of obj
							//  middle l tiles of bg
							COORD_2D sae_indx_r_mid_coord;
							sae_indx_r_mid_coord.x = sae_indx_r_coord.x;
							sae_indx_r_mid_coord.y = sae_indx_r_coord.y +1;
							wrapping_tile_coord(&sae_indx_r_mid_coord);
							int sea_indx_r_mid = sae_indx_r_mid_coord.y*map_width_unit_tile + sae_indx_r_mid_coord.x;
							int se_indx_r_mid = sea_indx_r_mid >> 1;
							unsigned short sae_tid_r_mid;
							lower_or_higher = sea_indx_r_mid % 2;
							if (lower_or_higher == 0)
							{
								// extract lower 8-bit of pse
								sae_tid_r_mid = pse[se_indx_r_mid] & 0x00FF;
							}
							else
							{
								// extract lower 8-bit of pse
								sae_tid_r_mid = (pse[se_indx_r_mid] & 0xFF00) >> 8;
							}

							if ((cas_tile_map_id[rand_cat][1*3 + 2]+CAR_TILE_OFFSET_IN_VRAM) == sae_tid_r_mid)
							{
								cnd_chk = cnd_chk | 0x00000100;
							}
							else
							{
								// CARCAS TID 24 (garden) == CARCAS TID 0 (green) [index in carcas_data.s file]
								// CARCAS TID 26 (garden) == CARCAS TID 2 (green) [index in tiles-carcas_v20260329.s file / VRAM]
								if ((sae_tid_r_mid == 26 && cas_tile_map_id[rand_cat][1*3 + 2] == 0) 
									|| (sae_tid_r_mid == 2 && cas_tile_map_id[rand_cat][1*3 + 2] == 24))
								{
									cnd_chk = cnd_chk | 0x00000100;
								} 
							}  
						}
						else // no r adjacent
						{
							cnd_chk = cnd_chk | 0x00000100;
						}

						// check AdL and ML => CL
						COORD_2D sae_indx_l_coord;
						sae_indx_l_coord.x = sae_curr_x-1;
						sae_indx_l_coord.y = sae_curr_y;
						wrapping_tile_coord(&sae_indx_l_coord);
						int sae_indx_l = sae_indx_l_coord.y*map_width_unit_tile + sae_indx_l_coord.x;
						int se_indx_l = sae_indx_l >> 1;
						lower_or_higher = sae_indx_l % 2;
						unsigned short sae_tid_l;
						if (lower_or_higher == 0)
						{
							// extract lower 8-bit of pse
							sae_tid_l = pse[se_indx_l] & 0x00FF;
						}
						else
						{
							// extract higher 8-bit of pse
							sae_tid_l = (pse[se_indx_l] & 0xFF00) >> 8;
						}
						if (sae_tid_l != 0 )
						{
							cnd_flg = cnd_flg | 0x10000000;
							//	middle l tiles of obj
							//  middle r tiles of bg
							COORD_2D sae_indx_l_mid_coord;
							sae_indx_l_mid_coord.x = sae_indx_l_coord.x;
							sae_indx_l_mid_coord.y = sae_indx_l_coord.y +1;
							wrapping_tile_coord(&sae_indx_l_mid_coord);
							int sea_indx_l_mid = sae_indx_l_mid_coord.y*map_width_unit_tile + sae_indx_l_mid_coord.x;
							int se_indx_l_mid = sea_indx_l_mid >> 1;
							unsigned short sae_tid_l_mid;
							lower_or_higher = sea_indx_l_mid % 2;
							if (lower_or_higher == 0)
							{
								// extract lower 8-bit of pse
								sae_tid_l_mid = pse[se_indx_l_mid] & 0x00FF;
							}
							else
							{
								// extract lower 8-bit of pse
								sae_tid_l_mid = (pse[se_indx_l_mid] & 0xFF00) >> 8;
							}

							if ((cas_tile_map_id[rand_cat][1*3 + 0]+CAR_TILE_OFFSET_IN_VRAM) == sae_tid_l_mid)
							{
								cnd_chk = cnd_chk | 0x00001000;
							}
							else
							{
								// CARCAS TID 24 (garden) == CARCAS TID 0 (green) [index in carcas_data.s file]
								// CARCAS TID 26 (garden) == CARCAS TID 2 (green) [index in tiles-carcas_v20260329.s file / VRAM]
								if ((sae_tid_l_mid == 26 && cas_tile_map_id[rand_cat][1*3 + 0] == 0) 
									|| (sae_tid_l_mid == 2 && cas_tile_map_id[rand_cat][1*3 + 0] == 24))
								{
									cnd_chk = cnd_chk | 0x00001000;
								} 
							}
							
						}
						else // no r adjacent
						{
							cnd_chk = cnd_chk | 0x00001000;
						}

						// cnd_flg = 0x00000000 | 0x00001000;
						// cnd_chk =  0x00001111;
						// adj and match conds are valid, then allow put down the tile
						if (cnd_flg != 0 && cnd_chk == 0x00001111)
						{
							// sfx
							mmEffectEx(&sfx_tile_down);

							// logic
							COORD_2D tile_wrap_coord;
							for (cas_r = 0; cas_r < 3; cas_r++)
							{
								for (cas_col=0; cas_col<3; cas_col++)
								{
									tile_wrap_coord.x = sae_curr_x + cas_col;
									tile_wrap_coord.y = sae_curr_y + cas_r;
									wrapping_tile_coord(&tile_wrap_coord);
									sea_idx = tile_wrap_coord.y*map_width_unit_tile + tile_wrap_coord.x; 
									// sea_idx = sae_curr + cas_r*map_width_unit_tile + cas_col; 
									se_idx = sea_idx >> 1;
									if (sea_idx % 2 == 0)
									{
										// write to lower 8-bit of pse, preseve the higher 8-bit of pse
										pse[se_idx] = (pse[se_idx] & 0xFF00) | ((cas_tile_map_id[rand_cat][cas_r*3 + cas_col]+CAR_TILE_OFFSET_IN_VRAM) & 0x00FF);
									}
									else
									{
										// write higer 8-bit of pse, preserve the lower 8 bit of pse
										pse[se_idx] = (pse[se_idx] & 0x00FF) | (((cas_tile_map_id[rand_cat][cas_r*3 + cas_col]+CAR_TILE_OFFSET_IN_VRAM)<<8)  & 0xFF00);
									}
								}
							}

							// game state is allowed to change only when the tile is put down
							carcassonne_number_of_tiles = carcassonne_number_of_tiles +1;
							car_cat_track[rand_cat_id] = car_cat_track[rand_cat_id] + 1;
							// save the tile into conceptual carcassonne map
							COORD_2D car_coord;
							map_tile_to_ctile(sae_curr_x, sae_curr_y, &car_coord.x, &car_coord.y);
							carcassonne_full_map[carcassonne_number_of_tiles-1].car_tid = rand_cat;
							carcassonne_full_map[carcassonne_number_of_tiles-1].car_map_coord = car_coord.y*CAR_MAP_WIDTH_x + car_coord.x;
							
							current_game_state = MEEPLE_START;
							// current_game_state = GET_TILE;

							// ===
							// TRACK GAME FEATURE
							// ===
								// CITY
							// void create_cartilemap_node (u16* flag_array, u16 flag_array_size_width, u16 feature_type_idx,
							// GAME_FEATURES cartilemap_id, COORD_2D cartilemap_coord,
							// GAME_FEATURE_NODE_ptr* cartilemap_node_array, u16 cartilemap_node_array_sz)
							create_cartilemap_node(feature_end_open_flgs, feature_end_open_flgs_width, city_idx,
													rand_cat_id, car_coord, 
													track_game_city_nodes, track_game_city_nodes_sz);
							// void insert_nodes_into_existent_ftrs (GAME_FEATURE_NODE_START* ftr_game_array, u16 ftr_game_array_sz, 
							// 							GAME_FEATURE_NODE_ptr* new_nodes_array, u16 new_node_array_sz)

							insert_nodes_into_existent_ftrs(track_game_cities, track_game_cities_sz,
															track_game_city_nodes, track_game_city_nodes_sz);
							// void check_all_merge_possibilities (GAME_FEATURE_NODE_START* ftr_game_array, u16 ftr_game_array_size)
							check_all_merge_possibilities(track_game_cities, track_game_cities_sz);
							// void report_num_game_features (GAME_FEATURE_NODE_START* game_uf_array, u16 game_uf_array_sz, u32* result)
							report_num_game_features(track_game_cities, track_game_cities_sz,
												track_game_fcities, track_game_cities_sz, 
												&num_game_cities, &num_game_fcities);
								// STREET
							// void create_cartilemap_node (u16* flag_array, u16 flag_array_size_width, u16 feature_type_idx,
							// 				GAME_FEATURES cartilemap_id, COORD_2D cartilemap_coord,
							// 				GAME_FEATURE_NODE_ptr* cartilemap_node_array, u16 cartilemap_node_array_sz)
							create_cartilemap_node(feature_end_open_flgs, feature_end_open_flgs_width, str_idx,
													rand_cat_id, car_coord, 
													track_game_str_nodes, track_game_str_nodes_sz);
							// void insert_nodes_into_existent_ftrs (GAME_FEATURE_NODE_START* ftr_game_array, u16 ftr_game_array_sz, 
							// 							GAME_FEATURE_NODE_ptr* new_nodes_array, u16 new_node_array_sz)

							insert_nodes_into_existent_ftrs(track_game_strs, track_game_strs_sz,
															track_game_str_nodes, track_game_str_nodes_sz);
							// void check_all_merge_possibilities (GAME_FEATURE_NODE_START* ftr_game_array, u16 ftr_game_array_size)
							check_all_merge_possibilities(track_game_strs, track_game_strs_sz);
							// void report_num_game_features (GAME_FEATURE_NODE_START* game_uf_array, u16 game_uf_array_sz, u32* result)
							report_num_game_features(track_game_strs, track_game_strs_sz,
												track_game_fstrs, track_game_fstrs_sz, 
												&num_game_strs, &num_game_fstrs);
								
									// FIELDs
							// void track_fields_game (GAME_FEATURE_NODE_START* field_feature_array, u16 field_feature_array_sz,
							// 				unsigned short *cur_car_tile_map_asm_id, COORD_2D curr_tile_coord_wo_wrap)
							COORD_2D cur_tile_wo_wrap_coord;
							cur_tile_wo_wrap_coord.x = sae_curr_x;
							cur_tile_wo_wrap_coord.y = sae_curr_y;
							track_fields_game(track_game_fds, track_game_field_sz,
												cas_tile_map_id[rand_cat], cur_tile_wo_wrap_coord);
							report_num_game_features(track_game_fds, track_game_field_sz,
												NULL, 1, 
												&num_game_fds, &num_game_ffds);
							sae_x_before_meeple_decision = sae_curr_x;
							sae_y_before_meeple_decision = sae_curr_y;
							//====
							// POINT COUNT
							//====
							// save to the conceptual carmap upper layer
							carcassonne_full_map_layer1[carcassonne_number_of_tiles-1].car_tid = carcassonne_number_of_tiles-1;
							// because the graphical information is stored dynamically in `carcassonne_full_map_layer1_graphic`,
							// so index into `carcassonne_full_map_layer1_graphic` gives the information to draw the ctile.
							carcassonne_full_map_layer1[carcassonne_number_of_tiles-1].car_map_coord = car_coord.y*CAR_MAP_WIDTH_x + car_coord.x;
							
								//CITY
							// u32 count_newly_fcity_fstreet_points (GAME_FEATURE_NODE_START* game_f_array, u16 game_f_array_sz,
							// 					u8* encountered_array, GAME_FEATURES array_feature)
							fcity_points = fcity_points 
											+ 2*count_newly_fcity_fstreet_points(track_game_fcities, track_game_cities_sz,
																				encountered_fcities, CITY);
								//STREET
							fstr_points = fstr_points
											+ count_newly_fcity_fstreet_points(track_game_fstrs, track_game_fstrs_sz,
																				encountered_fstrs, STREET);
							
							// void delete_array_finished_structures (GAME_FEATURE_NODE_START* game_f_array, u16 game_f_array_sz)
							// delete_array_finished_structures(track_game_fstrs, track_game_fstrs_sz);
							// init_array(encountered_fstrs, track_game_fstrs_sz);
								
								// MEEPLE
								// === RETRIEVE?
								// when the feature is merged, the meeples which owns the cities related
								// to the merged feature, must be updated
							// Check among all meeple, whether any of them have a finished feature related to the just-put-down tile. 
							u32 iter_meeple=0, idx_fcity=0; // each player has 7 meeples
							bool retrieve_meeple=false, not_count=false;
							for (iter_meeple=0; iter_meeple < 7; iter_meeple++)
							{
								if(players[0].player_meeples[iter_meeple].owned_feature_type != NA_FEATURE)
								{
									GAME_FEATURE_NODE_START *features_arr = NULL;
									u16 features_arr_sz = 0;
									s32 *just_f = NULL;

									switch(players[0].player_meeples[iter_meeple].owned_feature_type)
									{
										case CITY:
											{
												features_arr = track_game_fcities;
												features_arr_sz = track_game_cities_sz;
												just_f = idx_just_fcity;
												break;
											}
										case STREET:
											{
												features_arr = track_game_fstrs;
												features_arr_sz = track_game_fstrs_sz;
												just_f = idx_just_fstrs;
												break;
											}
										case CHURCH:
											{
												features_arr_sz = 0;
												break;
											}
										default:
											break;
									}
									// sweep through the fcities arr to find 
									// which fciti the meeple owns.
									if (features_arr_sz!=0)
									{
										u32 iter_fcities =0;
										for(iter_fcities=0; iter_fcities<features_arr_sz; iter_fcities++)
										{
											// if (players[0].player_meeples[iter_meeple].owned_feature_root.root == features_arr[iter_fcities].root)
											if (node_exist_by_node_addr(features_arr[iter_fcities].root, players[0].player_meeples[iter_meeple].owned_feature_root.root))
											{
												retrieve_meeple = true;
												s32 iter_idx =0;
												for (iter_idx=0; iter_idx< 4; iter_idx++)
												{
													if (iter_fcities == just_f[iter_idx])
													{
														break;
													}
												}
												if (iter_idx==4)
													// the just-finished city is not registered
												{
													// register it..
													not_count = true;
													just_f[idx_fcity] = iter_fcities;
													idx_fcity = idx_fcity+1;
												}
												break;
											}
										}
									}
									else
									{
										u16 ref_tile_idx = players[0].player_meeples[iter_meeple].carcasonne_tile_pos;
										COORD_2D ref_tile_pos = convert_1D_to_2D_coord(carcassonne_full_map[ref_tile_idx].car_map_coord, CAR_MAP_WIDTH_x);
										if (players[0].player_meeples[iter_meeple].owned_feature_type == CHURCH)
										{
											// check the fulfilling of 8 surrounding carcassonne tiles.
											u16 num_tile_adj = 0, iter = 0;
											for (iter =0; iter< carcassonne_number_of_tiles; iter++)
											{
												COORD_2D car_2d_pos = convert_1D_to_2D_coord(carcassonne_full_map[iter].car_map_coord, CAR_MAP_WIDTH_x);
												if (((car_2d_pos.y == (ref_tile_pos.y-1)) && (car_2d_pos.x == (ref_tile_pos.x-1)))
													|| ((car_2d_pos.y == (ref_tile_pos.y-1)) && (car_2d_pos.x == (ref_tile_pos.x)))
													|| ((car_2d_pos.y == (ref_tile_pos.y-1)) && (car_2d_pos.x == (ref_tile_pos.x+1)))
													|| ((car_2d_pos.y == (ref_tile_pos.y)) && (car_2d_pos.x == (ref_tile_pos.x-1)))
													|| ((car_2d_pos.y == (ref_tile_pos.y)) && (car_2d_pos.x == (ref_tile_pos.x+1)))
													|| ((car_2d_pos.y == (ref_tile_pos.y+1)) && (car_2d_pos.x == (ref_tile_pos.x-1)))
													|| ((car_2d_pos.y == (ref_tile_pos.y+1)) && (car_2d_pos.x == (ref_tile_pos.x)))
													|| ((car_2d_pos.y == (ref_tile_pos.y+1)) && (car_2d_pos.x == (ref_tile_pos.x+1))))
												{
													num_tile_adj = num_tile_adj +1;
												}

											}

											if (num_tile_adj==8)
											{
												retrieve_meeple = true;
												not_count = true;
											}

										}
									}
									// let the player retrieve the meeple
									// & marked the just-finished cities, 
									// so that no other meeple can occupied this already owned,
									// finished cities
									if (retrieve_meeple)
									{
										// earn points
										if (not_count)
										{
											// sfx
											mmEffectEx(&sfx_gain_pnts);
											
											// logic
											u32 total_points = 0;
											switch(players[0].player_meeples[iter_meeple].owned_feature_type)
											{
												case STREET:
												case CITY:
												{
													// u32 traverse_and_count(GAME_FEATURE_NODE_ptr feature_root, DIRECTION parent_dir, GAME_FEATURES feature)
													DIRECTION pdir = NA_DIR;
													GAME_FEATURE_NODE encountered_strjucs_arr[6]=
													{
														{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
														{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
														{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
														{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
														{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
														{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}
													};
													total_points = total_points + traverse_and_count(features_arr[just_f[idx_fcity-1]].root, pdir, 
																						players[0].player_meeples[iter_meeple].owned_feature_type,
																						encountered_strjucs_arr, 6);
													break;
												}
												case CHURCH:
												{
													total_points = total_points + 9;
													break;
												}
												default:
												{
													break;
												}
											}
											
											switch(players[0].player_meeples[iter_meeple].owned_feature_type)
											{
												case CITY:
													{
														total_points = total_points*2;
														break;
													}
												case CHURCH:
												case STREET:
												default:
													break;
											}
											players[0].points = players[0].points +total_points;
											not_count=false;
										}

										// let player retrieve the meeple
										players[0].player_meeples[iter_meeple].owned_feature_type = NA_FEATURE;
										players[0].player_meeples[iter_meeple].owned_feature_root.root = NULL;
										players[0].cur_meeple = players[0].cur_meeple -1;
										players[0].remained_meeple = players[0].remained_meeple +1;
											// delete the meeple
										
										carcassonne_full_map_layer1_graphic_meeple[players[0].player_meeples[iter_meeple].carcasonne_tile_pos][(players[0].player_meeples[iter_meeple].pos.y)*3 + players[0].player_meeples[iter_meeple].pos.x]= 0;
											// reset the condition
										
										
										retrieve_meeple = false;
									}
								}

							}
						}
						else {
							// sfx
							mmEffectEx(&sfx_invalid_tile);
						}

					};

				}
				else
				{
					// (tonc_input.h) INLINE int key_tri_shoulder()   // R/L : +/-
					// rot_dir = rot_dir + 1*key_tri_shoulder();
					if (key_hit(KEY_R))
					{
						// sfx
						mmEffectEx(&sfx_cur_rot);

						// logic
						if ( rand_cat == rand_cat_max)
							rand_cat = rand_cat_min;
						else
							rand_cat = rand_cat + 1;
					}
					else if (key_hit(KEY_L))
					{
						// sfx
						mmEffectEx(&sfx_cur_rot);

						// logic
						if (rand_cat == rand_cat_min)
							rand_cat = rand_cat_max;
						else
							rand_cat = rand_cat -1;
					}
					else
					{
						// nothing
					};
					
					//rand_cat = rand_cat + rot_dir;
					// load the cas graphics into the cas_tile_buffer = buffer of the cursor
					for (cas_r = 0; cas_r < 3; cas_r++)
					{
						for (cas_col=0; cas_col<3; cas_col++)
						{
							//				  CBB TILE_index	
							memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
								&elem_cas_tile_set[cas_tile_map_id[rand_cat][cas_r*3 + cas_col]+CAR_TILE_OFFSET_IN_VRAM], 
								16 // 1 DTILE = 16 x u32
							);
						}
					}

					// ==== 
					// FEATURE REPORT
					// 1. at the moment, no need to store just report -> must delete the feature.
					// ====
						// void feature_report_per_cartilemap_implementation (u16* feature_flag_array, u16 feature_flag_array_sz,
						// 							unsigned short *cur_car_tile_map_asm_id
						// 							)
					init_feature_flgs(feature_end_open_flgs, feature_flgs_size);
					feature_report_per_cartilemap_implementation(feature_end_open_flgs, feature_end_open_flgs_width,
																 cas_tile_map_id[rand_cat]);
						// void report_amount_features_per_cartilemap (u16* flag_array, u16 flag_array_size, u16* result, u16 result_sz)
					report_amount_features_per_cartilemap(feature_end_open_flgs, feature_flgs_size, amount_type_features_percatile, amount_type_features_percatile_sz);
			
				};

			};
		
		if (current_game_state == MEEPLE_START && carcassonne_number_of_tiles <= CAR_TILES_MAX)
		{
			asx_prev = asx;
			bg1_pt_prev = bg1_pt;
			current_game_state = MEEPLE_EXPLORE;	
			
		}

		if (current_game_state == MEEPLE_EXPLORE && carcassonne_number_of_tiles <= CAR_TILES_MAX)
		{

			for (cas_r = 0; cas_r < 3; cas_r++)
			{
				for (cas_col=0; cas_col<3; cas_col++)
				{
					unsigned short tile_bg1_sid = bg1_tile_map_id[0][cas_r*3 + cas_col];
					//				  CBB TILE_index	
					memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
						&elem_bg1_tile_set[tile_bg1_sid], 
						16 // 1 DTILE = 16 x u32
					);
				}
			}

			// draw the field, and allow to change to another field.
			// changing to another field by left/right shoulder button.
			// 1. choose the first field tree -> update the `carcassonne_full_map_layer1_graphic` 
			// 2. a render function to start filling up the screen area in the bg1 according to the `carcassonne_full_map_layer1_graphic`
			// in relative to the current position of the cursor.
			// The cursor is always in the middle of the screen, screen size in [ctile] unit: WxH = 12 x 9
			// IN ACTION:
			// Experiment with the render function in 2.

			// find the first not null field.
			u32 iter_field=0;
			for (iter_field=prev_drawn_field; iter_field<track_game_field_sz; iter_field++)
			{
				if (track_game_fds[iter_field].root!=NULL)
				{
					break;
				}
			}

			// draw_trees_field (track_game_fds[iter_field].root,
			// 			carcassonne_full_map_layer1, carcassonne_full_map_layer1_graphic);
						// DEBUG
			// GAME_FEATURE_NODE_ptr tst = NULL;
			// draw_trees_field (tst,
			// 			carcassonne_full_map_layer1, carcassonne_full_map_layer1_graphic);


			if (key_hit(KEY_R))
			{
				// reset the graphic, so that only 1 field is drawn at a time
				init_graphic_arrays(carcassonne_full_map_layer1_graphic, CAR_TILES_MAX);


				if ((iter_field < track_game_field_sz)
					&& track_game_fds[iter_field].root != NULL)
				{
					draw_trees_field (track_game_fds[iter_field].root,
						carcassonne_full_map_layer1, carcassonne_full_map_layer1_graphic);
				}
				
				// render_cur_screen(sae_prev.x, sae_prev.y, sae_curr_x, sae_curr_y,
				// carcassonne_full_map_layer1, pse_1, carcassonne_full_map_layer1_graphic,
				// &tst_mvflag, &tst_updflg, &tst_start_ct, &tst_end_ct, &tst_rd_tid);	
				
				// count the fcity points in the current field
					// u32 count_field_points (CAR_MAP_INFO* car_fmap_layer1, CAS_TILE_MAP* car_fmap_layer1_graphic,
					// 		GAME_FEATURE_NODE_START* fcity_arr, u16 fcity_arr_sz)
				field_points = count_field_points (carcassonne_full_map_layer1, carcassonne_full_map_layer1_graphic,
						track_game_fcities, track_game_cities_sz);

				// change to another field, next time.
				if (iter_field < (track_game_field_sz-2))
				{
					prev_drawn_field = iter_field+1;
				}
				else
				{
					prev_drawn_field = 0;
				}
				
			}

			if (key_hit(KEY_L))
			{
				// copy the bg1_graphic_meeple into the bg1_graphic,
				// in order to show the placed-down meeple on the game area.
				copy_graphic_arrays(carcassonne_full_map_layer1_graphic_meeple, CAR_TILES_MAX,
									carcassonne_full_map_layer1_graphic, CAR_TILES_MAX);

			}

			// Change to decision phase
			if (key_hit(KEY_SELECT))
			{
				// CANCEL THE ACTION
				// change game state
				current_game_state = MEEPLE_DECISION;

				// set the BGs position back to current putdown tile
				bg_rotscale_ex(&bgaff, &asx_prev);
				REG_BG_AFFINE[2]= bgaff;
				
				REG_BG_OFS[1]= bg1_pt_prev;

				
			}
			// cancel the exploration
			if (key_hit(KEY_B))
			{
				// CANCEL THE ACTION
				// change game state
				current_game_state = GET_TILE;


				// RESET for dynamic infor of bg1 reg
				// 1. reset the drawn field index to 0.
				// so that, whenver start in the `MEEPLE_EXPLORE`,
				// the field drawn indx start from 0. 
				cur_drawn_field_idx = 0;
				// 2. reset the graphical graphic information.
				init_graphic_arrays(carcassonne_full_map_layer1_graphic, CAR_TILES_MAX);
					// apply the effect of the reset graphic array
				render_cur_screen(sae_prev.x, sae_prev.y, sae_curr_x, sae_curr_y,
				carcassonne_full_map_layer1, pse_1, carcassonne_full_map_layer1_graphic,
				&tst_mvflag, &tst_updflg, &tst_start_ct, &tst_end_ct, &tst_rd_tid);
					// reset
				prev_drawn_field = 0;
				field_points = 0;

				// reset the just-finished feature array
				idx_just_fcity[0] = -1;
				idx_just_fcity[1] = -1;
				idx_just_fcity[2] = -1;
				idx_just_fcity[3] = -1;

				idx_just_fstrs[0] = -1;
				idx_just_fstrs[1] = -1;
				idx_just_fstrs[2] = -1;
				idx_just_fstrs[3] = -1;
			}
		}

		if (current_game_state == MEEPLE_DECISION && carcassonne_number_of_tiles <= CAR_TILES_MAX)
		{

			// load the cas graphics into the buffer of the cursor: the ARROW
			for (cas_r = 0; cas_r < 3; cas_r++)
			{
				for (cas_col=0; cas_col<3; cas_col++)
				{
					if (cas_r == 0 && cas_col == 0)
					{
						// arrow TID = 10 [index in tiles-bg1.s file]
						//				  CBB TILE_index
						memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
							&elem_bg1_tile_set[10], 
							16 // 1 DTILE = 16 x u32
						);						
					}
					else
					{
						//  transparent tile
						//				  CBB TILE_index
						memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
							&elem_bg1_tile_set[0], 
							16 // 1 DTILE = 16 x u32
						);					
					}

				}
			}

			if (key_hit(KEY_A))
			{
				bool MEEPLE_PUT_DOWN_VALID = false;
				GAME_FEATURE_NODE_START meeple_owned_feature;
				meeple_owned_feature.root=NULL;
				bool from_finished_feature = false;
				u32 meeple_x=0, meeple_y=0;
				meeple_x = (x-obj_x_min)/8;
				meeple_y = (y-obj_y_min)/8;
				// to use with func `create_cartilemap_node`
				u16 meeple_nodes_sz= 10;
				GAME_FEATURE_NODE_ptr meeple_nodes[meeple_nodes_sz];
				init_cartilemap_node_array(meeple_nodes,meeple_nodes_sz);

				// player data registration

				// === PUTDOWN
				// at the current meeple 
				// 1. check which feature the meeple wants to claim, create the feature node for the meeple
				u16 meeple_tile_vram_id = cas_tile_map_id[rand_cat][meeple_y*3 + meeple_x] + CAR_TILE_OFFSET_IN_VRAM;
				GAME_FEATURES meeple_feature_type = meeple_tile_vram_description[meeple_tile_vram_id];
				COORD_2D meeple_position;
				meeple_position = convert_1D_to_2D_coord(carcassonne_full_map[carcassonne_number_of_tiles-1].car_map_coord, CAR_MAP_WIDTH_x);
				u32 node_idx_link_meeple = 0;
				DIRECTION meeple_node_open_dir = NA_DIR;
				switch (meeple_feature_type)
				{
					case STREET:
					case CITY:
						{
							debug_meeple_field = false;
							create_cartilemap_node(feature_end_open_flgs, feature_end_open_flgs_width, (u16)meeple_feature_type,
													rand_cat_id, meeple_position, 
													meeple_nodes, meeple_nodes_sz);
							// 1.2 need to link the meeple to the correct node based on the meeple position
							// on the current carcassonne tile, only if there are multiple nodes of the same feature
							// on the current carcasonne tile.
							if (amount_type_features_percatile[(u16)meeple_feature_type] >= 1)
							{
								// according to the game carcassonne graphic,
								// if there are more than two nodes of the same feature exists,
								// the tile that meeple claim of the feature 
								// can NEVER be in the middle.
								// In other word, in this case,
								// the position of the meeple should match with the opening 
								// direction of the node.
								for (node_idx_link_meeple=0; node_idx_link_meeple<amount_type_features_percatile[(u16)meeple_feature_type]; node_idx_link_meeple++)
								{
									if (((meeple_nodes[node_idx_link_meeple]->child_top_lk) != (&end_node))
										&& (meeple_y==0))
									{
										debug_node_idx_link_meeple = node_idx_link_meeple;
										meeple_node_open_dir = TOP;
										debug_meeple_dir = TOP;
										break;
									}
									if (((meeple_nodes[node_idx_link_meeple]->child_r_lk) != (&end_node))
										&& (meeple_x==2))
									{
										debug_node_idx_link_meeple = node_idx_link_meeple;
										meeple_node_open_dir = RIGHT;
										debug_meeple_dir = RIGHT;
										break;
									}
									if (((meeple_nodes[node_idx_link_meeple]->child_bot_lk) != (&end_node))
										&& (meeple_y==2))
									{
										debug_node_idx_link_meeple = node_idx_link_meeple;
										meeple_node_open_dir = BOT;
										debug_meeple_dir = BOT;
										break;
									}
									if (((meeple_nodes[node_idx_link_meeple]->child_l_lk) != (&end_node))
										&& (meeple_x==0))
									{
										debug_node_idx_link_meeple = node_idx_link_meeple;
										meeple_node_open_dir = LEFT;
										debug_meeple_dir = LEFT;
										break;
									}

								}
							}
							// else
							// {
							
							// }
							break;
						}
					case FIELD:
						{
							debug_meeple_field = true;

							COORD_2D cur_tile_wo_wrap_coord;
							cur_tile_wo_wrap_coord.x = sae_x_before_meeple_decision;
							cur_tile_wo_wrap_coord.y = sae_y_before_meeple_decision;
							create_field_nodes( cas_tile_map_id[rand_cat], cur_tile_wo_wrap_coord,
												meeple_nodes, meeple_nodes_sz);
							// 1.2 need to link the meeple to the correct node based on the meeple position
							// on the current carcassonne tile, only if there are multiple nodes of the same feature
							// on the current carcasonne tile.
							// if (amount_type_features_percatile[(u16)meeple_feature_type] >= 1)
							{
								for (node_idx_link_meeple=0; node_idx_link_meeple<meeple_nodes_sz; node_idx_link_meeple++)
								{
									if (meeple_nodes[node_idx_link_meeple]!=NULL)
									{
										if ((meeple_x<2) && (meeple_y<2))
										{

											
											if ((meeple_nodes[node_idx_link_meeple]->ty)%2 == 0
												&& (meeple_nodes[node_idx_link_meeple]->tx)%2 == 0)
											{
												
												// meeple_node_open_dir = NA_DIR;
												debug_node_idx_link_meeple = node_idx_link_meeple;
												debug_meeple_dir = meeple_node_open_dir;
												debug_meeples_pos.x = meeple_nodes[node_idx_link_meeple]->tx;
												debug_meeples_pos.y = meeple_nodes[node_idx_link_meeple]->ty;
												break;
											}
											
										}

										if ((meeple_x==2) && (meeple_y<2))
										{

											
											if ((meeple_nodes[node_idx_link_meeple]->ty)%2 == 0
												&& (meeple_nodes[node_idx_link_meeple]->tx)%2 == 1)
											{
												
												// meeple_node_open_dir = NA_DIR;
												debug_node_idx_link_meeple = node_idx_link_meeple;
												debug_meeple_dir = meeple_node_open_dir;
												debug_meeples_pos.x = meeple_nodes[node_idx_link_meeple]->tx;
												debug_meeples_pos.y = meeple_nodes[node_idx_link_meeple]->ty;
												break;
											}
											
										}

										if ((meeple_x<2) && (meeple_y==2))
										{

											
											if ((meeple_nodes[node_idx_link_meeple]->ty)%2 == 1
												&& (meeple_nodes[node_idx_link_meeple]->tx)%2 == 0)
											{
												
												// meeple_node_open_dir = NA_DIR;
												debug_node_idx_link_meeple = node_idx_link_meeple;
												debug_meeple_dir = meeple_node_open_dir;
												debug_meeples_pos.x = meeple_nodes[node_idx_link_meeple]->tx;
												debug_meeples_pos.y = meeple_nodes[node_idx_link_meeple]->ty;
												break;
											}
											
										}

										if ((meeple_x==2) && (meeple_y==2))
										{

											
											if ((meeple_nodes[node_idx_link_meeple]->ty)%2 == 1
												&& (meeple_nodes[node_idx_link_meeple]->tx)%2 == 1)
											{
												
												// meeple_node_open_dir = NA_DIR;
												debug_node_idx_link_meeple = node_idx_link_meeple;
												debug_meeple_dir = meeple_node_open_dir;
												debug_meeples_pos.x = meeple_nodes[node_idx_link_meeple]->tx;
												debug_meeples_pos.y = meeple_nodes[node_idx_link_meeple]->ty;
												break;
											}
											
										}
									}
									

								}
								
							}
							// else
							// {
							
							// }
							break;
						}
					case CHURCH:
					default:
						{
							// at the moment, not allow to put the meeple down,
							break;
						}

				}
				// 2. sweep through the corresponding unfinished+finished feature structure
					// check whether there are any valid put-down meeple,
					// if not indicate the invalid, and continue the game in phase `MEEPLE_DECISION`
				if (meeple_nodes[0]==NULL)
				{
					MEEPLE_PUT_DOWN_VALID = false;
					debug_invalid_node = true;
					debug_invalid_no_root = false;
					debug_invalid_another_meeple = false;

				}
				else
				{
					debug_invalid_node = false;
					// to check whether the feature node belong to the feature structure
					// 3. sweep through all the used meeple to see
					// whether the feature structure is already owned.
					GAME_FEATURE_NODE_START *meeple_ufeature_arr = NULL, *meeple_ffeature_arr = NULL;
					u16 meeple_ufeature_arr_sz= 0, meeple_ffeature_arr_sz= 0;
					s32 *just_f = NULL;
						// to check whether the feature node belong to the feature structure
					switch(meeple_feature_type)
					{
						case CITY:
							{
								meeple_ufeature_arr = track_game_cities;
								meeple_ufeature_arr_sz = track_game_cities_sz;

								meeple_ffeature_arr = track_game_fcities;
								meeple_ffeature_arr_sz = track_game_cities_sz;

								just_f = idx_just_fcity;
								break;
							}
						case STREET:
							{
								meeple_ufeature_arr = track_game_strs;
								meeple_ufeature_arr_sz = track_game_strs_sz;

								meeple_ffeature_arr = track_game_fstrs;
								meeple_ffeature_arr_sz = track_game_fstrs_sz;

								just_f = idx_just_fstrs;
								break;
							}
						case FIELD:
							{
								meeple_ufeature_arr = track_game_fds;
								meeple_ufeature_arr_sz = track_game_field_sz;

								meeple_ffeature_arr = NULL;
								meeple_ffeature_arr_sz = 0;

								// just_f = idx_just_fstrs; /// ????
							}
						default:
							break;
					}
					// to check whether the feature node belong to the unfinished feature structure
					u32 iter=0;
					GAME_FEATURE_NODE_ptr meeple_found_node_cond=NULL, meeple_found_node=NULL;
					for(iter=0; iter<meeple_ufeature_arr_sz; iter++)
					{
						debug_num_fds = meeple_ufeature_arr_sz;
						// found_node_cond = node_exist_return_node(fcity_arr[iter_fc].root, temp_node, &found_node);
						if (meeple_feature_type == CITY 
							|| meeple_feature_type == STREET)
						{
							meeple_found_node_cond=node_exist_return_node(meeple_ufeature_arr[iter].root, meeple_nodes[node_idx_link_meeple], &meeple_found_node);
							if (meeple_found_node_cond!=NULL)
							{
								if((meeple_node_open_dir==TOP)
									&& (meeple_found_node->child_top_lk != &end_node))
								{
									meeple_owned_feature.root = meeple_ufeature_arr[iter].root;
									break;
								}
								if((meeple_node_open_dir==RIGHT)
									&& (meeple_found_node->child_r_lk != &end_node))
								{
									meeple_owned_feature.root = meeple_ufeature_arr[iter].root;
									break;
								}
								if(meeple_node_open_dir==BOT
									&& (meeple_found_node->child_bot_lk != &end_node))
								{
									meeple_owned_feature.root = meeple_ufeature_arr[iter].root;
									break;
								}
								if(meeple_node_open_dir==LEFT
									&& (meeple_found_node->child_l_lk != &end_node))
								{
									meeple_owned_feature.root = meeple_ufeature_arr[iter].root;
									break;
								}
									
							}
						}
						else if (meeple_feature_type == FIELD)
						{
							if (node_exist(meeple_ufeature_arr[iter].root, meeple_nodes[node_idx_link_meeple]))
							{
								meeple_owned_feature.root = meeple_ufeature_arr[iter].root;
								break;
							}
						}
						
					}
					
					if (meeple_owned_feature.root==NULL)
					{
						// ===
						// the meeple wants to claim a finsihed feature
						// ===
						from_finished_feature = true;
						debug_meeple_ufin = false;
						debug_meeple_fin = true;
						debug_num_fds = meeple_ffeature_arr_sz;
						for(iter=0; iter<meeple_ffeature_arr_sz; iter++)
						{
							// found_node_cond = node_exist_return_node(fcity_arr[iter_fc].root, temp_node, &found_node);
							meeple_found_node_cond=node_exist_return_node(meeple_ffeature_arr[iter].root, meeple_nodes[node_idx_link_meeple], &meeple_found_node);
							
							if (meeple_found_node_cond!=NULL)
							{

								s32 iter_idx =0;
								for (iter_idx=0; iter_idx< 4; iter_idx++)
								{
									if (just_f[iter_idx]== iter)
									{
										break;
									}
								}
								if (iter_idx==4)
								{
									// the finished cities has never been claimed before
									// the current meeple takes it
									MEEPLE_PUT_DOWN_VALID = true;
									debug_invalid_no_root = false;

									if((meeple_node_open_dir==TOP)
										&& (meeple_found_node->child_top_lk != &end_node))
									{
										meeple_owned_feature.root = meeple_ffeature_arr[iter].root;
										break;
									}
									if((meeple_node_open_dir==RIGHT)
										&& (meeple_found_node->child_r_lk != &end_node))
									{
										meeple_owned_feature.root = meeple_ffeature_arr[iter].root;
										break;
									}
									if((meeple_node_open_dir==BOT)
										&& (meeple_found_node->child_bot_lk != &end_node))
									{
										meeple_owned_feature.root = meeple_ffeature_arr[iter].root;
										break;
									}
									if((meeple_node_open_dir==LEFT)
										&& (meeple_found_node->child_l_lk != &end_node))
									{
										
										meeple_owned_feature.root = meeple_ffeature_arr[iter].root;
										break;
									}

								}
								else
								{
									// the finished cities has been claimed before
									// the current meeple CAN NOT take it
									MEEPLE_PUT_DOWN_VALID = false;
									debug_invalid_no_root = true;
									debug_invalid_node = false;
									debug_invalid_another_meeple = false;
								}
								
							}
						}
						// if (meeple_owned_feature.root == NULL)
						// {
						// 	debug_num_fds = 16;
						// }
					}
					else
					{
						from_finished_feature = false;
						// ===
						// the meeple wants to claim an unfinished feature
						// ===
						debug_meeple_ufin = true;
						debug_meeple_fin = false;
						// sweep through all the used meeple to see whether this feature already owned
						u32 meeple_iter=0, another_meeple_owned_feature_idx = 0;
						bool another_meeple_owned_feature = false;
						for (meeple_iter=0; meeple_iter < 7; meeple_iter++)
						{
							if (players[0].player_meeples[meeple_iter].owned_feature_type == meeple_feature_type)
							{
								if (node_exist_by_node_addr(meeple_owned_feature.root, players[0].player_meeples[meeple_iter].owned_feature_root.root))
								// if (players[0].player_meeples[meeple_iter].owned_feature_root.root == meeple_owned_feature.root)
								{
									another_meeple_owned_feature_idx = meeple_iter;
									another_meeple_owned_feature = true;
									break;
								}
							}
						}
						if (another_meeple_owned_feature)
						{
							MEEPLE_PUT_DOWN_VALID = false;
							debug_invalid_another_meeple = true;
							debug_invalid_no_root = false;
							debug_invalid_node = false;
						}
						else
						{
							MEEPLE_PUT_DOWN_VALID = true;
							debug_invalid_another_meeple = false;
						}
					}
				}
				if (meeple_feature_type == CHURCH)
				{	
					MEEPLE_PUT_DOWN_VALID = true;
					u16 ref_tile_idx = carcassonne_number_of_tiles-1;
					COORD_2D ref_tile_pos = convert_1D_to_2D_coord(carcassonne_full_map[ref_tile_idx].car_map_coord, CAR_MAP_WIDTH_x);
						// check the fulfilling of 8 surrounding carcassonne tiles.
					u16 num_tile_adj = 0, iter = 0;
					for (iter =0; iter< carcassonne_number_of_tiles; iter++)
					{
						COORD_2D car_2d_pos = convert_1D_to_2D_coord(carcassonne_full_map[iter].car_map_coord, CAR_MAP_WIDTH_x);
						if (((car_2d_pos.y == (ref_tile_pos.y-1)) && (car_2d_pos.x == (ref_tile_pos.x-1)))
							|| ((car_2d_pos.y == (ref_tile_pos.y-1)) && (car_2d_pos.x == (ref_tile_pos.x)))
							|| ((car_2d_pos.y == (ref_tile_pos.y-1)) && (car_2d_pos.x == (ref_tile_pos.x+1)))
							|| ((car_2d_pos.y == (ref_tile_pos.y)) && (car_2d_pos.x == (ref_tile_pos.x-1)))
							|| ((car_2d_pos.y == (ref_tile_pos.y)) && (car_2d_pos.x == (ref_tile_pos.x+1)))
							|| ((car_2d_pos.y == (ref_tile_pos.y+1)) && (car_2d_pos.x == (ref_tile_pos.x-1)))
							|| ((car_2d_pos.y == (ref_tile_pos.y+1)) && (car_2d_pos.x == (ref_tile_pos.x)))
							|| ((car_2d_pos.y == (ref_tile_pos.y+1)) && (car_2d_pos.x == (ref_tile_pos.x+1))))
						{
							num_tile_adj = num_tile_adj +1;
						}

					}
					if (num_tile_adj==8)
					{
						from_finished_feature = true;
					}
					else
					{
						from_finished_feature = false;
					}

				}
				if (MEEPLE_PUT_DOWN_VALID)
				{
					// reset the just-finished feature array
					idx_just_fcity[0] = -1;
					idx_just_fcity[1] = -1;
					idx_just_fcity[2] = -1;
					idx_just_fcity[3] = -1;

					idx_just_fstrs[0] = -1;
					idx_just_fstrs[1] = -1;
					idx_just_fstrs[2] = -1;
					idx_just_fstrs[3] = -1;
					// 2. update the bg scroll position, and the correct cursor relative to screen position 
					// before exiting to `GET_TILE` 
					asx = asx_prev;
					bg1_pt= bg1_pt_prev;
						// set the obj position back to original
					x = INIT_OBJ_X;
					y = INIT_OBJ_Y;
					// 3. change current_game_state
					current_game_state = GET_TILE;

					if (from_finished_feature)
					{
						if (players[0].remained_meeple == 0)
						{
							// sfx
							mmEffectEx(&sfx_invalid_tile);
							
							// logic
							// no more meeple to count points for this finished feature
							// load the cas graphics into the buffer of the cursor: the shaded
							for (cas_r = 0; cas_r < 3; cas_r++)
							{
								for (cas_col=0; cas_col<3; cas_col++)
								{
									if (cas_r == 0 && cas_col == 0)
									{
										// arrow TID = 10 [index in tiles-bg1.s file]
										//				  CBB TILE_index
										memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
											&elem_bg1_tile_set[11], 
											16 // 1 DTILE = 16 x u32
										);						
									}
									else
									{
										//  transparent tile
										//				  CBB TILE_index
										memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
											&elem_bg1_tile_set[0], 
											16 // 1 DTILE = 16 x u32
										);					
									}

								}
							}
							current_game_state = MEEPLE_DECISION;
						}
						else
						{
							// sfx
							mmEffectEx(&sfx_gain_pnts);
							
							// logic
							// the player has points, 
							// but no need register the meeple,
							// or change the player meeple status
							// earn points
							u32 total_points = 0;
							switch(meeple_feature_type)
							{
								case STREET:
								case CITY:
								{
									// u32 traverse_and_count(GAME_FEATURE_NODE_ptr feature_root, DIRECTION parent_dir, GAME_FEATURES feature)
									DIRECTION pdir = NA_DIR;
									GAME_FEATURE_NODE encountered_strjucs_arr[6]=
									{
										{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
										{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
										{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
										{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
										{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
										{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}
									};
									total_points = total_points + traverse_and_count(meeple_owned_feature.root, pdir, meeple_feature_type,
																		encountered_strjucs_arr, 6);
									break;
								}
								case CHURCH:
								{
									total_points = total_points +9;
									break;
								}
								default:
								{
									break;
								}
							}
							switch(meeple_feature_type)
							{
								case CITY:
									{
										total_points = 2*total_points;
										break;
									}
								case CHURCH:
								case STREET:
								default:
									break;
							}
							players[0].points = players[0].points +total_points;
						}
					}
					else
					{

						u32 meeple_iter=0;
						for (meeple_iter=0; meeple_iter < 7; meeple_iter++)
						{
							if (players[0].player_meeples[meeple_iter].owned_feature_type == NA_FEATURE)
							{
								break;
							}
							
						}
						if (meeple_iter<7)
							// there is empty meeple to register this feature
						{
							// sfx
							mmEffectEx(&sfx_meep_down);

							// logic
							players[0].player_meeples[meeple_iter].owned_feature_type = meeple_feature_type;
							players[0].player_meeples[meeple_iter].owned_feature_root.root = meeple_owned_feature.root;	
							players[0].player_meeples[meeple_iter].pos.y = 	meeple_y;
							players[0].player_meeples[meeple_iter].pos.x = 	meeple_x;
							players[0].player_meeples[meeple_iter].carcasonne_tile_pos = carcassonne_number_of_tiles-1;	
							players[0].cur_meeple = players[0].cur_meeple +1;
							players[0].remained_meeple = players[0].remained_meeple -1;
							// delete the retrieved meeple
							switch (meeple_feature_type)
							{
								case FIELD:
									{
										carcassonne_full_map_layer1_graphic_meeple[carcassonne_number_of_tiles-1][(meeple_y)*3 + meeple_x]= 13;
										break;
									} 
								default:
									{
										carcassonne_full_map_layer1_graphic_meeple[carcassonne_number_of_tiles-1][(meeple_y)*3 + meeple_x]= 12;
										break;
									}

							}
						}
						else
						{
							// sfx
							mmEffectEx(&sfx_invalid_tile);
							
							// logic
							// load the cas graphics into the buffer of the cursor: the shaded
							for (cas_r = 0; cas_r < 3; cas_r++)
							{
								for (cas_col=0; cas_col<3; cas_col++)
								{
									if (cas_r == 0 && cas_col == 0)
									{
										// arrow TID = 10 [index in tiles-bg1.s file]
										//				  CBB TILE_index
										memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
											&elem_bg1_tile_set[11], 
											16 // 1 DTILE = 16 x u32
										);						
									}
									else
									{
										//  transparent tile
										//				  CBB TILE_index
										memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
											&elem_bg1_tile_set[0], 
											16 // 1 DTILE = 16 x u32
										);					
									}

								}
							}
							current_game_state = MEEPLE_DECISION;
						}
						
					}
				}
				else
				{
					// sfx
					mmEffectEx(&sfx_invalid_tile);
					
					// logic
					// debug_num_fds = 13;
					// load the cas graphics into the buffer of the cursor: the shaded
					for (cas_r = 0; cas_r < 3; cas_r++)
					{
						for (cas_col=0; cas_col<3; cas_col++)
						{
							if (cas_r == 0 && cas_col == 0)
							{
								// arrow TID = 10 [index in tiles-bg1.s file]
								//				  CBB TILE_index
								memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
									&elem_bg1_tile_set[11], 
									16 // 1 DTILE = 16 x u32
								);						
							}
							else
							{
								//  transparent tile
								//				  CBB TILE_index
								memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
									&elem_bg1_tile_set[0], 
									16 // 1 DTILE = 16 x u32
								);					
							}

						}
					}
					current_game_state = MEEPLE_DECISION;
					
				}
				// delete the `meeple_nodes`
				switch (meeple_feature_type)
				{
					case STREET:
					case CITY:
						{
							u32 iter=0;
							for (iter=0; iter<amount_type_features_percatile[(u16)meeple_feature_type]; iter++)
							{
								delete_node(meeple_nodes[iter]);
							}
							break;
						}
					case FIELD:
						{
							u32 iter=0;
							for (iter=0; iter<meeple_nodes_sz; iter++)
							{
								if (meeple_nodes[iter]!=NULL)
								{
									delete_node(meeple_nodes[iter]);
								}
								
							}
							break;
						}
					default:
						break;
				}
				init_cartilemap_node_array(meeple_nodes,meeple_nodes_sz);
			}

			if (key_hit(KEY_B))
			{
				// CANCEL THE ACTION
				// change game state
				current_game_state = MEEPLE_EXPLORE;

				// set the BGs to the just-put-down tile
				asx = asx_prev;
				bg1_pt= bg1_pt_prev;

				// set the obj position back to original
				x = INIT_OBJ_X;
				y = INIT_OBJ_Y;

			}

		}
		
		if ((carcassonne_number_of_tiles == CAR_TILES_MAX) 
			&& (current_game_state == GET_TILE))
		{
			// should allow to put down the meeple on the last tile

			// count the ufinished cities for players
			// CITY
			u32 iter_feature=0;
			for(iter_feature=0; iter_feature<track_game_cities_sz; iter_feature++)
			{
				if(track_game_cities[iter_feature].root != NULL)
				{
					u32 meeple_iter=0;
					for (meeple_iter=0; meeple_iter < 7; meeple_iter++)
					{
						if (players[0].player_meeples[meeple_iter].owned_feature_type == CITY)
						{
							if (node_exist_by_node_addr(track_game_cities[iter_feature].root, players[0].player_meeples[meeple_iter].owned_feature_root.root))
							{
								break;
							}
						}
					}
					if (meeple_iter == 7)
					{
						// this unfinished city is not owned by the player
						// no points count for this unfinished city
						player_uf_points = player_uf_points + 0;
					}
					else
					{
						// this unfinished city is not owned by the player with one or more meeples
						// points count for this unfinished city
						DIRECTION pdir = NA_DIR;
						GAME_FEATURE_NODE encountered_strjucs_arr[6]=
						{
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}
						};
						player_uf_points = player_uf_points + traverse_and_count(track_game_cities[iter_feature].root, pdir, players[0].player_meeples[meeple_iter].owned_feature_type,
															encountered_strjucs_arr, 6);

					}
				}	
			}
			
			//STREET
			for(iter_feature=0; iter_feature<track_game_strs_sz; iter_feature++)
			{
				if(track_game_cities[iter_feature].root != NULL)
				{
					u32 meeple_iter=0;
					for (meeple_iter=0; meeple_iter < 7; meeple_iter++)
					{
						if (players[0].player_meeples[meeple_iter].owned_feature_type == STREET)
						{
							if (node_exist_by_node_addr(track_game_strs[iter_feature].root, players[0].player_meeples[meeple_iter].owned_feature_root.root))
							{
								break;
							}
						}
					}
					if (meeple_iter == 7)
					{
						// this unfinished city is not owned by the player
						// no points count for this unfinished city
						player_uf_points = player_uf_points + 0;
					}
					else
					{
						// this unfinished city is not owned by the player with one or more meeples
						// points count for this unfinished city
						DIRECTION pdir = NA_DIR;
						GAME_FEATURE_NODE encountered_strjucs_arr[6]=
						{
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
							{0, NA_FEATURE, -1, -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}
						};
						player_uf_points = player_uf_points + traverse_and_count(track_game_strs[iter_feature].root, pdir, players[0].player_meeples[meeple_iter].owned_feature_type,
															encountered_strjucs_arr, 6);

					}
				}	
			}

			// FIELD
			for(iter_feature=0; iter_feature<track_game_field_sz; iter_feature++)
			{
				if(track_game_fds[iter_feature].root != NULL)
				{
					u32 meeple_iter=0;
					for (meeple_iter=0; meeple_iter < 7; meeple_iter++)
					{
						if (players[0].player_meeples[meeple_iter].owned_feature_type == FIELD)
						{
							if (node_exist_by_node_addr(track_game_fds[iter_feature].root, players[0].player_meeples[meeple_iter].owned_feature_root.root))
							{
								break;
							}
						}
					}
					if (meeple_iter == 7)
					{
						// this unfinished field is not owned by the player
						// no points count for this unfinished field
						player_uf_points = player_uf_points + 0;
					}
					else
					{
						// this unfinished field is not owned by the player with one or more meeples
						// points count for this unfinished field
						init_graphic_arrays(carcassonne_map_field_for_points, CAR_TILES_MAX);
						draw_trees_field (track_game_fds[iter_feature].root,
						carcassonne_full_map_layer1, carcassonne_map_field_for_points);
						player_field_points = player_field_points + count_field_points (carcassonne_full_map_layer1, carcassonne_map_field_for_points,
																				track_game_fcities, track_game_cities_sz);

					}
				}	
			}

			// CHURCH
			{
				u32 meeple_iter=0;
				for (meeple_iter=0; meeple_iter < 7; meeple_iter++)
				{
					if (players[0].player_meeples[meeple_iter].owned_feature_type == CHURCH)
					{
						u16 ref_tile_idx = players[0].player_meeples[meeple_iter].carcasonne_tile_pos;
						COORD_2D ref_tile_pos = convert_1D_to_2D_coord(carcassonne_full_map[ref_tile_idx].car_map_coord, CAR_MAP_WIDTH_x);
						// check the fulfilling of 8 surrounding carcassonne tiles.
						u16 iter = 0;
						for (iter =0; iter< carcassonne_number_of_tiles; iter++)
						{
							COORD_2D car_2d_pos = convert_1D_to_2D_coord(carcassonne_full_map[iter].car_map_coord, CAR_MAP_WIDTH_x);
							if (((car_2d_pos.y == (ref_tile_pos.y-1)) && (car_2d_pos.x == (ref_tile_pos.x-1)))
								|| ((car_2d_pos.y == (ref_tile_pos.y-1)) && (car_2d_pos.x == (ref_tile_pos.x)))
								|| ((car_2d_pos.y == (ref_tile_pos.y-1)) && (car_2d_pos.x == (ref_tile_pos.x+1)))
								|| ((car_2d_pos.y == (ref_tile_pos.y)) && (car_2d_pos.x == (ref_tile_pos.x-1)))
								|| ((car_2d_pos.y == (ref_tile_pos.y)) && (car_2d_pos.x == (ref_tile_pos.x+1)))
								|| ((car_2d_pos.y == (ref_tile_pos.y+1)) && (car_2d_pos.x == (ref_tile_pos.x-1)))
								|| ((car_2d_pos.y == (ref_tile_pos.y+1)) && (car_2d_pos.x == (ref_tile_pos.x)))
								|| ((car_2d_pos.y == (ref_tile_pos.y+1)) && (car_2d_pos.x == (ref_tile_pos.x+1))))
							{
								player_uch = player_uch +1;
							}

						}
						// include the church tile itself into the points
						player_uch = player_uch +1;
					}
				}
			}	
			

			current_game_state = END;
		}

		if (current_game_state == END)
		{
				const TILE8 end_tiles[1]=
			{
				// bg tile8: 8bit/pixel = 2hex/pixel
				// {{0x10000001, 0x01111110, 0x01111110, 0x01111110,
				//   0x01111110, 0x01111110, 0x01111110, 0x10000001}},

			{{0x00000050, 0x05000000, 
			  0x05050500, 0x00050505,
			  0x05050500, 0x00050505, 
			  0x05050500, 0x00050505,
			  0x05050500, 0x00050505, 
			  0x05050500, 0x00050505,
			  0x05050500, 0x00050505, 
			  0x00000050, 0x05000000}}
			};
			for (cas_r = 0; cas_r < 3; cas_r++)
			{
				for (cas_col=0; cas_col<3; cas_col++)
				{
					//				  CBB TILE_index	
					memcpy32(&tile_mem[4][cas_r*8 + cas_col*2], 
						&end_tiles[0], 
						16 // 1 DTILE = 16 x u32
					);
				}
			}
				//CITY
			// u32 count_newly_fcity_fstreet_points (GAME_FEATURE_NODE_START* game_f_array, u16 game_f_array_sz,
			// 					u8* encountered_array, GAME_FEATURES array_feature)
			ufcity_points = ufcity_points 
							+ count_newly_fcity_fstreet_points(track_game_cities, track_game_cities_sz,
																encountered_ufcities, CITY);
				//STREET
			ufstr_points = ufstr_points
							+ count_newly_fcity_fstreet_points(track_game_strs, track_game_strs_sz,
																encountered_ufstrs, STREET);
			
			// // void delete_array_finished_structures (GAME_FEATURE_NODE_START* game_f_array, u16 game_f_array_sz)
			// delete_array_finished_structures(track_game_fstrs, track_game_fstrs_sz);
			// init_array(encountered_fstrs, track_game_fstrs_sz);

				//FIELD
			// draw the field, and allow to change to another field.
			// changing to another field by left/right shoulder button.
			// 1. choose the first field tree -> update the `carcassonne_full_map_layer1_graphic` 
			// 2. a render function to start filling up the screen area in the bg1 according to the `carcassonne_full_map_layer1_graphic`
			// in relative to the current position of the cursor.
			// The cursor is always in the middle of the screen, screen size in [ctile] unit: WxH = 12 x 9
			// IN ACTION:
			// Experiment with the render function in 2.

			// find the first not null field.
			u32 iter_field=0;
			for (iter_field=prev_drawn_field; iter_field<track_game_field_sz; iter_field++)
			{
				if (track_game_fds[iter_field].root!=NULL)
				{
					break;
				}
			}

			if (key_hit(KEY_R))
			{
				// reset the graphic, so that only 1 field is drawn at a time
				init_graphic_arrays(carcassonne_full_map_layer1_graphic, CAR_TILES_MAX);


				if ((iter_field < track_game_field_sz)
					&& track_game_fds[iter_field].root != NULL)
				{
					draw_trees_field (track_game_fds[iter_field].root,
						carcassonne_full_map_layer1, carcassonne_full_map_layer1_graphic);
				}
				
				// render_cur_screen(sae_prev.x, sae_prev.y, sae_curr_x, sae_curr_y,
				// carcassonne_full_map_layer1, pse_1, carcassonne_full_map_layer1_graphic,
				// &tst_mvflag, &tst_updflg, &tst_start_ct, &tst_end_ct, &tst_rd_tid);	
				
				// count the fcity points in the current field
					// u32 count_field_points (CAR_MAP_INFO* car_fmap_layer1, CAS_TILE_MAP* car_fmap_layer1_graphic,
					// 		GAME_FEATURE_NODE_START* fcity_arr, u16 fcity_arr_sz)
				field_points = count_field_points (carcassonne_full_map_layer1, carcassonne_full_map_layer1_graphic,
						track_game_fcities, track_game_cities_sz);

				// change to another field, next time.
				if (iter_field < (track_game_field_sz-2))
				{
					prev_drawn_field = iter_field+1;
				}
				else
				{
					prev_drawn_field = 0;
				}
				
			}

			if (key_hit(KEY_L))
			{
				// copy the bg1_graphic_meeple into the bg1_graphic,
				// in order to show the placed-down meeple on the game area.
				copy_graphic_arrays(carcassonne_full_map_layer1_graphic_meeple, CAR_TILES_MAX,
									carcassonne_full_map_layer1_graphic, CAR_TILES_MAX);

			}
				
		}
	
		// In this example, there is only 1 sprite of size 64 pixel x 64 pixel (= 8 TILE x 8 TILE)
		oam_copy(oam_mem, obj_buffer, 1);	// only need to update one

		// write text
		s32 ctile_idx=0, ctile_idy=0;
		s32 render_tile_idx=0, render_tile_idy=0;	
		map_tile_to_ctile(sae_curr_x, sae_curr_y, &ctile_idx, &ctile_idy);
		map_ctile_to_tile(ctile_idx, ctile_idy, &render_tile_idx, &render_tile_idy, true);
		
		// tte_printf("#{es;P}tid-ct_x/y-left-oc/fc-ost/fst-of/ff:\n%d-%ld/%ld-%d/%d-%d/%d-%d/%d-%d/%d\nprev_field:%d",
		// 	rand_cat_id, ctile_idx, ctile_idy,
		// 	carcassonne_number_of_tiles, CAR_TILES_MAX, 
		// 	num_game_cities, num_game_fcities,
		// 	num_game_strs, num_game_fstrs,
		// 	num_game_fds, num_game_ffds,
		// 	prev_drawn_field
		// 	);

		// ====
		// to make sure that the printed text is not updated every frame!
		// if the printed text is updated per every frame, which is so fast -> flickering effect.
		// ====
		u16 eo_flgs_iter=0, type_idx=0;
		char* eoflgs[amount_type_features_percatile_sz*4];
		for (type_idx=0; type_idx<amount_type_features_percatile_sz; type_idx++)
		{
			for (eo_flgs_iter=0; eo_flgs_iter<4; eo_flgs_iter++)
			{
				switch(feature_end_open_flgs[type_idx*feature_end_open_flgs_width + eo_flgs_iter])
				{
					case 0x0111: // 273
						eoflgs[type_idx*4 + eo_flgs_iter]= "torcbclc";
						break;
					case 0x1101: // 4353
						eoflgs[type_idx*4 +eo_flgs_iter]= "tcrcbolc";
						break;
					case 0x1110: // 4368
						eoflgs[type_idx*4 +eo_flgs_iter]= "tcrcbclo";
						break;	
					case 0x1011: // 4113
						eoflgs[type_idx*4 +eo_flgs_iter]= "tcrobclc";
						break;
					case 0x0101: // 257
						eoflgs[type_idx*4 +eo_flgs_iter]= "torcbolc";
						break;
					case 0x1010: // 4112
						eoflgs[type_idx*4 +eo_flgs_iter]= "tcrobclo";
						break;
					case 0x0010: // 16
						eoflgs[type_idx*4 +eo_flgs_iter]= "torobclo";
						break;
					case 0x0001: // 1
						eoflgs[type_idx*4 +eo_flgs_iter]= "torobolc";
						break;
					case 0x1000: // 4096
						eoflgs[type_idx*4 +eo_flgs_iter]= "tcrobolo";
						break;
					case 0x0100: // 256
						eoflgs[type_idx*4 +eo_flgs_iter]= "torcbolo";
						break;
					case 0x0011: // 17
						eoflgs[type_idx*4 +eo_flgs_iter]= "torobclc";
						break;
					case 0x1001: // 4097
						eoflgs[type_idx*4 +eo_flgs_iter]= "tcrobolc";
						break;
					case 0x1100: // 4352
						eoflgs[type_idx*4 +eo_flgs_iter]= "tcrcbolo";
						break;
					case 0x0110: // 272
						eoflgs[type_idx*4 +eo_flgs_iter]= "torcbclo";
						break;
					case 0x0000: // 0
						eoflgs[type_idx*4 +eo_flgs_iter]= "torobolo";
						break;		
					default:
						eoflgs[type_idx*4 +eo_flgs_iter]="NA";
				}
			}
		}
		
		if (prev_num_game_cities!=num_game_cities
			|| prev_num_game_fcities!=num_game_fcities
			|| prev_feature_end_open_flgs[0]!=feature_end_open_flgs[city_idx*feature_end_open_flgs_width +0]
			|| prev_feature_end_open_flgs[1]!=feature_end_open_flgs[city_idx*feature_end_open_flgs_width +1]
			|| prev_feature_end_open_flgs[2]!=feature_end_open_flgs[city_idx*feature_end_open_flgs_width +2]
			|| prev_feature_end_open_flgs[3]!=feature_end_open_flgs[city_idx*feature_end_open_flgs_width +3]
			|| prev_num_game_strs!=num_game_strs
			|| prev_num_game_fstrs!=num_game_fstrs
			|| prev_feature_end_open_flgs[4]!=feature_end_open_flgs[str_idx*feature_end_open_flgs_width +0]
			|| prev_feature_end_open_flgs[5]!=feature_end_open_flgs[str_idx*feature_end_open_flgs_width +1]
			|| prev_feature_end_open_flgs[6]!=feature_end_open_flgs[str_idx*feature_end_open_flgs_width +2]
			|| prev_feature_end_open_flgs[7]!=feature_end_open_flgs[str_idx*feature_end_open_flgs_width +3]
			|| prev_ctile_coord.x != ctile_idx
			|| prev_ctile_coord.y != ctile_idy
			|| prev_num_game_fds!=num_game_fds
			|| prev_num_game_ffds!=num_game_ffds
			|| prev_field_points != field_points
			) 
		{

		// cpt =city per tile
		// oc = open game city
		// fc = finised game city
		// tte_printf("#{es;P}tid-ct_x/y-left-oc/fc-ost/fst-of/ff:\n%d-%ld/%ld-%d/%d-%d/%d-%d/%d-%d/%d\ncpt:%d-%s/%s/%s/%s\nstpt:%d-%s/%s/%s/%s",
		// 	rand_cat_id, ctile_idx, ctile_idy,
		// 	carcassonne_number_of_tiles, CAR_TILES_MAX, 
		// 	num_game_cities, num_game_fcities,
		// 	num_game_strs, num_game_fstrs,
		// 	num_game_fds, num_game_ffds,
		// 	amount_type_features_percatile[city_idx],eoflgs[city_idx*4+0], eoflgs[city_idx*4+1], eoflgs[city_idx*4+2], eoflgs[city_idx*4+3],
		// 	amount_type_features_percatile[str_idx],eoflgs[str_idx*4+0], eoflgs[str_idx*4+1], eoflgs[str_idx*4+2], eoflgs[str_idx*4+3]
		// 	);

		// tte_printf("#{es;P}oc/fc-ost/fst-of/ff-mdir/total/pts/f/uf:\n%d/%d-%d/%d-%d/%d-%d/%d/%d/%d/%d-mf/in/ir/im:%d/%d/%d/%d/\ncpt:%d-%s/%s/%s/%s-fds/midx:%d/%d\nstpt:%d-%s/%s/%s/%s",
		// 	num_game_cities, num_game_fcities,
		// 	num_game_strs, num_game_fstrs,
		// 	num_game_fds, num_game_ffds,
		// 	debug_meeple_dir, players[0].remained_meeple, players[0].points, debug_meeple_fin, debug_meeple_ufin, 
		// 	debug_meeple_field,debug_invalid_node, debug_invalid_no_root, debug_invalid_another_meeple,
		// 	amount_type_features_percatile[city_idx],eoflgs[city_idx*4+0], eoflgs[city_idx*4+1], eoflgs[city_idx*4+2], eoflgs[city_idx*4+3], debug_num_fds, debug_node_idx_link_meeple,
		// 	amount_type_features_percatile[str_idx],eoflgs[str_idx*4+0], eoflgs[str_idx*4+1], eoflgs[str_idx*4+2], eoflgs[str_idx*4+3]
		// 	);

		
		
		tte_printf("#{es;P}tid-ct_x/y-left-oc/fc-ost/fst-of/ff:\n%d-%d/%d-%d/%d-%d/%d-%d/%d-%d/%d\npts-fd:%d-fc:%d-fstr:%d-ufc:%d-ufstr:%d\nmeeples/pts/uf/fds/uch:%d/%d/%d/%d/%d",
			rand_cat_id, ctile_idx, ctile_idy,
			carcassonne_number_of_tiles, CAR_TILES_MAX, 
			num_game_cities, num_game_fcities,
			num_game_strs, num_game_fstrs,
			num_game_fds, num_game_ffds,
			field_points, fcity_points, fstr_points,
			ufcity_points, ufstr_points,
			players[0].remained_meeple, players[0].points, player_uf_points, player_field_points, player_uch
			);

		// tte_printf("#{es;P}tid-ct_x/y-left-mf/mps:\n%d-%ld/%ld-%d/%d-%d/%d.%d\nmeeples/pts:%d/%d-mdir/f/uf:%d/%d/%d-in/ir/im:%d/%d/%d\n",
		// 	rand_cat_id, ctile_idx, ctile_idy,
		// 	carcassonne_number_of_tiles, CAR_TILES_MAX, 
		// 	debug_meeple_field, debug_meeples_pos.x, debug_meeples_pos.y,
		// 	players[0].remained_meeple, players[0].points,
		// 	debug_meeple_dir, debug_meeple_fin, debug_meeple_ufin, 
		// 	debug_invalid_node, debug_invalid_no_root, debug_invalid_another_meeple
		// 	);
		
		// POINT COUNT
		prev_field_points = field_points;

		// TRACKING
		
		// no need to update the rand_cat_id, 
		// because it is updated automatically with `num_game_cities`  
		// or `feature_end_open_flgs`
		
		// update the num_game_cities
			// city
		prev_num_game_cities= num_game_cities;
		prev_num_game_fcities= num_game_fcities;
			// street
		prev_num_game_strs= num_game_strs;
		prev_num_game_fstrs= num_game_fstrs;
			// field
		prev_num_game_fds = num_game_fds;
		prev_num_game_ffds = num_game_ffds;

		// update the end/open feature per cartilemap flags
			// city
		prev_feature_end_open_flgs[0]=feature_end_open_flgs[city_idx*feature_end_open_flgs_width +0];
		prev_feature_end_open_flgs[1]=feature_end_open_flgs[city_idx*feature_end_open_flgs_width +1];
		prev_feature_end_open_flgs[2]=feature_end_open_flgs[city_idx*feature_end_open_flgs_width +2];
		prev_feature_end_open_flgs[3]=feature_end_open_flgs[city_idx*feature_end_open_flgs_width +3];
			// street
		prev_feature_end_open_flgs[4]=feature_end_open_flgs[str_idx*feature_end_open_flgs_width +0];
		prev_feature_end_open_flgs[5]=feature_end_open_flgs[str_idx*feature_end_open_flgs_width +1];
		prev_feature_end_open_flgs[6]=feature_end_open_flgs[str_idx*feature_end_open_flgs_width +2];
		prev_feature_end_open_flgs[7]=feature_end_open_flgs[str_idx*feature_end_open_flgs_width +3];

		// update the ctile coord
		prev_ctile_coord.x = ctile_idx;
		prev_ctile_coord.y = ctile_idy;
		}

	}
}

void load_gfx()
{
	const unsigned int *frontBitmap = titleBitmap;
    // memcpy32(vid_mem_front, frontBitmap, titleBitmapLen /4);
	memcpy32(vid_mem_front, frontBitmap, (240 * 160) / 4);
	memcpy16(&pal_bg_mem[0], titlePal, titlePalLen/2);
	return;
}

void reset_vram()
{

	memset32(vid_mem_front, 0, (240 * 160) / 4);
	// memcpy32(vid_mem_front, reset_map, titleBitmapLen /4);
	memcpy16(&pal_bg_mem[0], 0, 256);

}

typedef enum _SYS_STATE {
	TILE_SCREEN,
	TRANSIT_SCREEN,
	MAIN_GAME_LOOP
} SYS_STATE;

int main()
{
	SYS_STATE sys_state = TILE_SCREEN;

	while (1)
	{
		switch (sys_state)
			{
				case TILE_SCREEN:
					{
						irq_init(NULL);
						irq_add(II_VBLANK, NULL);
						load_gfx();
						REG_DISPCNT= DCNT_MODE4 | DCNT_BG2;

						//===
						// timer
						//===
						// setup the timer 2 for mmFrame
						// ~ 30ms (using the python file `TONC_practice/calculation.ipynb` to calculate)
						// REG_TM2D= 65044;

						//===
						// init text
						//===
						// Example code: `libtonc-examples/adv/tte_demo/source/main.c` - func `test_fonts`
						// 2. Initialize TTE for Mode 4 bitmap text
						// tte_init_bmp_default(4);              // macro for tte_init_bmp(4, &vwf_default, NULL)
						tte_init_bmp_default(4);
						// Or explicit renderer/font:
						// tte_init_bmp(4, &vwf_default, (fnDrawg)bmp8_drawg_b1cts);

						tte_init_con();
						const TFont *fontTable[4]=
						{
							&verdana9Font, &verdana9iFont, &verdana9bFont, &verdana10Font
						};

						tte_set_font_table(fontTable);
						// P: position, f: font (normal, italics, bold), ci: color from the palette of the current background
						// tte_printf("#{P:100,100;f:2;ci:43}PRESS START#{w:60}");

						u32 cnt =0;

						while(1)
						{
							VBlankIntrWait();
							key_poll();

							if (key_hit(KEY_ANY))
							{
								sys_state = TRANSIT_SCREEN;
								break;
							}

							if ((cnt%2) == 0)
							{
								tte_printf("#{P:81,101;f:2;ci:43}HOLD START#{w:60}");
							}
							else {
								tte_printf("#{P:80,100;f:2;ci:8}HOLD START#{w:60}");
							}
							cnt = cnt+1;

						}

						break;
					}
				case TRANSIT_SCREEN:
					{
						reset_vram();
						sys_state = MAIN_GAME_LOOP;
						break;
					}
				case MAIN_GAME_LOOP:
					{
						// Init interrupts and VBlank irq.
						irq_init(isr_master);
						irq_add(II_VBLANK, sound_funcs);

						// #define DCNT_OBJ			0x1000	//!< Enable objects
						// DCNT_OBJ = set 12th-bit to 1 =
						// in GBATEK- LCD I/O Display Control, 
						// it is defined as Screen Display OBJ  (0=Off, 1=On).
						// #define DCNT_OBJ_1D			0x0040	//!< OBJ-VRAM as array
						// DCNT_OBJ_1D = set 6th-bit to 1 =
						// using 1D sprite map mode to load the tile data.

						// BG 0 = for text
						// BG 1 = meeples, indications..
						// BG 2 = Carcassonne game map
						REG_DISPCNT= DCNT_MODE1 | DCNT_BG0 | DCNT_BG1 | DCNT_BG2 | DCNT_OBJ | DCNT_OBJ_1D;
						// REG_DISPCNT= DCNT_MODE1 | DCNT_BG1 | DCNT_BG2 | DCNT_OBJ | DCNT_OBJ_1D;


						// ====
						// init text
						// ====
						// Init BG 0 for text on screen entries, using CBB 
						tte_init_chr4c_b4_default(0, BG_CBB(CBB_0_TEXT)|BG_SBB(SBB_0_TEXT));
						tte_init_con();
						// left, top, right, bottom
						// tte_set_margins(8, 120, 232, 156);
						//	void win_textbox(int bgnr, int left, int top, int right, int bottom, int bldy)
						//	bgnr = bg for windows; coordinates in unit [pixel]
						//			   l,       r,
						//				  t         b	
						win_textbox(0, 8, 110, 232, 156, 8);

						//===
						// init objs
						//===
						init_reg_obj();

						// init the OAM, and make sure that 
						// the all the sprites (all 128 sprites) are hidden at the beginning.
						// The author inits 128 sprites, 
						// even though there is only one sprite (= 1 data of a sprite image stored in VRAM).
						// the function is in `./toolbox.c` 
						oam_init(obj_buffer, 128);
						
						// == 
						// BG2 aff testing
						// ==
						init_reg_bg();
						// test background tiles
						// SAE (screen affine entry) only 8 bit, and we have to write 16/32 bit !!!! because SEs is in VRAM
						// write 2 DTILEs at once

						// == 
						// BG1 regular, testing
						// ==
						init_reg_bg1 ();
						// IMPORTANT: bg1 has not been rolled to the same position as bg2 yet,
						// at the moment bg1 top left corner = screen top left corner. 
						// regular background SE is always 16-bit, whether reg background is 4bpp/ 8pp

						game_loop();
						break;
					}
				default:
					{
						break;
					}
			}

	}
	
	return 0;
}
