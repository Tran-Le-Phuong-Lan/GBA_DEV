#ifndef PLAYER_DATA_H
#define PLAYER_DATA_H

#include <tonc.h>
#include "feature_tracking.h"
#include "carcas_infos.h" 

typedef struct MEEPLE_DATA
{
	// position
    COORD_2D  x,y;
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

} ALIGN4 PLAYER, *PLAYER_ptr;

extern GAME_FEATURES meeple_tile_vram_description[29];

#endif