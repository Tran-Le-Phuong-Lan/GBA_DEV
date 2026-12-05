#include "player_data.h"


GAME_FEATURES meeple_tile_vram_description[29] = // manual update 
{
    // 0
    NA_FEATURE,
    // 1 
    NA_FEATURE, 
    // 2
    FIELD,
    // 3
    STREET,
    // 4
    STREET,
    // 5
    STREET,
    // 6
    STREET,
    // 7
    STREET,
    // 8
    STREET,
    // 9
    NA_FEATURE,
    // 10
    NA_FEATURE,
    // 11
    NA_FEATURE,
    // 12
    NA_FEATURE,
    // 13
    NA_FEATURE,
    // 14 
    CITY,
    // 15
    FIELD, 
    // 16
    FIELD, 
    // 17
    FIELD, 
    // 18
    FIELD, 
    // 19
    FIELD, 
    // 20
    FIELD, 
    // 21
    FIELD, 
    // 22
    FIELD, 
    // 23 
    CITY, 
    // 24 
    FIELD, 
    // 25 
    FIELD,
    // 26
    GARDEN, 
    // 27
    CHURCH,
    // 28
    MEEPLE_TILE

};

void init_meeple_data(MEEPLE_DATA_ptr meeple_arr)
{
    u32 iter=0;
    for (iter=0; iter< 7; iter++)
    {
        meeple_arr[iter].carcasonne_tile_pos = -1;
        meeple_arr[iter].pos.x = -1;
        meeple_arr[iter].pos.y = -1;
        meeple_arr[iter].owned_feature_type =NA_FEATURE;
        meeple_arr[iter].owned_feature_root.root =NULL;
    }
}

void init_player(PLAYER_ptr player)
{
    player->cur_meeple = 0;
    player->remained_meeple = 7;
    init_meeple_data(player->player_meeples);
    player->points = 0;

}

void init_players(PLAYER_ptr players_arr, u32 players_arr_sz)
{
    u32 iter=0;
    for(iter=0; iter<players_arr_sz; iter++)
    {
        init_player(&players_arr[iter]);
    }
}