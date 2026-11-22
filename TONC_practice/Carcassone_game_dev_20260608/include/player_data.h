#ifndef PLAYER_DATA_H
#define PLAYER_DATA_H

#include <tonc.h>
#include "feature_tracking.h"
#include "carcas_infos.h" 

typedef struct MEEPLE_DATA
{
    u16 carcasonne_tile_pos;
	// relative position
    COORD_2D  pos;
    // owns which feature
    GAME_FEATURES owned_feature_type;
    // root of the owned feature
    GAME_FEATURE_NODE_START owned_feature_root; 

} ALIGN4 MEEPLE_DATA, *MEEPLE_DATA_ptr;

typedef struct PLAYER
{
    u8 cur_meeple;
    u8 remained_meeple;
	MEEPLE_DATA player_meeples[7];
    u32 points;

} ALIGN4 PLAYER, *PLAYER_ptr;

void init_meeple_data(MEEPLE_DATA_ptr meeple_arr);
void init_player(PLAYER_ptr player);
void init_players(PLAYER_ptr players_arr, u32 players_arr_sz);

extern GAME_FEATURES meeple_tile_vram_description[29];

#endif