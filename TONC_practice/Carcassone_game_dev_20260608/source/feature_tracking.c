#include "feature_tracking.h"

GAME_FEATURE_NODE end_node =
{
    0,
    END_FEATURE,
    0,0,
    0,0,
    0,0,
    0,0,
    0,0,
    NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL
};

u32 number_tile_in_vram = 29; // manual update in file `tiles-walllite.s` or mGba -> load rom -> View tiles

GAME_FEATURES tile_vram_description[29] = // manual update 
{
    // 0
    NA_FEATURE,
    // 1 
    NA_FEATURE, 
    // 2
    FIELD,
    // 3
    STREET, // +FIELD
    // 4
    STREET, // +FIELD
    // 5
    STREET, // +FIELD
    // 6
    STREET, // +FIELD
    // 7
    STREET, // +FIELD
    // 8
    STREET, // +FIELD
    // 9
    STREET, // +FIELD
    // 10
    STREET, // +FIELD
    // 11
    STREET, // +FIELD
    // 12
    STREET, // +FIELD
    // 13
    STREET, // +FIELD
    // 14 (all open, open/end based on the adjacent tiles on the game map)
    CITY,
    // 15
    CITY, // +FIELD
    // 16
    CITY, // +FIELD
    // 17
    CITY, // +FIELD
    // 18
    CITY, // +FIELD
    // 19
    CITY, // +FIELD
    // 20
    CITY, // +FIELD
    // 21
    CITY, // +FIELD
    // 22
    CITY, // +FIELD
    // 23 (all open, open/end based on the adjacent tiles on the game map)
    CITY, 
    // 24 (special, 2 different nodes on the same tile)
    CITY, 
    // 25 (special, 2 different nodes on the same tile)
    CITY,
    // 26
    GARDEN, // +FIELD
    // 27
    CHURCH, // +FIELD
    // 28
    MEEPLE_TILE
};

void init_feature_flgs (u16* flag_array, u16 flag_array_size)
{
	int iter;
	for (iter=0; iter<flag_array_size; iter=iter+1)
	{
		flag_array[iter]=0xffff;
	}
	return;
}
void init_features_per_tilemap (GAME_FEATURE_NODE_START* feature_array, u16 feature_array_size)
{
	int iter;
	for (iter=0; iter<feature_array_size; iter=iter+1)
	{
		feature_array[iter].root=NULL;
	}
	return;
}

bool is_only_city_tile (unsigned short tile_vram_id)
{
	return (
		tile_vram_id == 14 // only city, all open
		|| tile_vram_id == 23
	);
}

// compute the adjacent coordinates 
// top: y-1 
// right: x+1
// bot: y+1
// left: x-1
COORD_2D adj_top_coord(GAME_FEATURE_NODE_ptr curr_node_ptr)
{
    COORD_2D result;
    result.x = curr_node_ptr->tx;
    result.y = curr_node_ptr->ty-1;
    return result;
}

COORD_2D adj_right_coord(GAME_FEATURE_NODE_ptr curr_node_ptr)
{
    COORD_2D result;
    result.x= curr_node_ptr->tx+1;
    result.y= curr_node_ptr->ty;
    return result;
}

COORD_2D adj_bot_coord(GAME_FEATURE_NODE_ptr curr_node_ptr)
{
    COORD_2D result;
    result.x= curr_node_ptr->tx;
    result.y= curr_node_ptr->ty+1;
    return result;
}

COORD_2D adj_left_coord(GAME_FEATURE_NODE_ptr curr_node_ptr)
{
    COORD_2D result;
    result.x= curr_node_ptr->tx-1;
    result.y= curr_node_ptr->ty;
    return result;
}

GAME_FEATURE_NODE_ptr create_node (s32 tx_coord, s32 ty_coord, u32 tid, GAME_FEATURES tile_feature, DIRECTION parent_direction)
{
    GAME_FEATURE_NODE_ptr new_node;
    new_node = (GAME_FEATURE_NODE_ptr)malloc(sizeof(GAME_FEATURE_NODE));
    if(new_node == NULL)
    {
        // malloc fails do not know how to handle yet
        return NULL;
    }
    else
    {
        switch (tile_feature)
        {
            case CITY:
                // in VRAM
                new_node->child_top_lk = NULL;
                new_node->child_r_lk = NULL;
                new_node->child_bot_lk = NULL;
                new_node->child_l_lk = NULL;
                
                if (tid == 15 || tid == 19 )
                {
                    // end in right/ bot
                    new_node->child_top_lk = NULL;
                    new_node->child_r_lk = &end_node;
                    new_node->child_bot_lk = &end_node;
                    new_node->child_l_lk = NULL;
                    
                } 
                if (tid == 17 || tid == 21) // tid= 24 handle dynamically
                {
                    new_node->child_top_lk = &end_node;
                    new_node->child_r_lk = NULL;
                    new_node->child_bot_lk = NULL;
                    new_node->child_l_lk = &end_node;
                }
                if (tid == 16 || tid == 20)
                {
                    // end in right/ bot
                    new_node->child_top_lk = NULL;
                    new_node->child_r_lk =NULL;
                    new_node->child_bot_lk = &end_node;
                    new_node->child_l_lk = &end_node;
                    
                }
                if (tid ==18 || tid == 22) // tid = 25 handled hynamically
                {
                    new_node->child_top_lk = &end_node;
                    new_node->child_r_lk = &end_node;
                    new_node->child_bot_lk = NULL;
                    new_node->child_l_lk = NULL;
                }
                break;
            
            case STREET: 
                // in VRAM, 
                new_node->child_top_lk = NULL;
                new_node->child_r_lk = NULL;
                new_node->child_bot_lk = NULL;
                new_node->child_l_lk = NULL;

                if(tid==3) // ATTENTION These street tile below,
                         // they can have end node based on their adjacent tile!
                {
                    new_node->child_top_lk=&end_node;
                    new_node->child_bot_lk=&end_node;
                }

                if(tid==4) // ATTENTION These street tile below,
                         // they can have end node based on their adjacent tile!
                {
                    new_node->child_r_lk=&end_node;
                    new_node->child_l_lk=&end_node;
                }

                if(tid==5)
                {
                    new_node->child_top_lk=&end_node;
                    new_node->child_r_lk=&end_node;
                }

                if(tid==6)
                {
                    new_node->child_r_lk=&end_node;
                    new_node->child_bot_lk=&end_node;
                }

                if(tid==7)
                {
                    new_node->child_bot_lk=&end_node;
                    new_node->child_l_lk=&end_node;   
                }

                if(tid==8)
                {
                    new_node->child_top_lk=&end_node;
                    new_node->child_l_lk=&end_node;
                }
                break;
            case FIELD:
            default:
                // CODE
                new_node->child_top_lk = NULL;
                new_node->child_r_lk = NULL;
                new_node->child_bot_lk = NULL;
                new_node->child_l_lk = NULL;
        }
        new_node->car_tid = tid;

        new_node->game_feature = tile_feature;

        new_node->tx = tx_coord;
        new_node->ty = ty_coord;

        new_node->parent_top_lk = NULL;
        new_node->parent_r_lk = NULL;
        new_node->parent_bot_lk = NULL;
        new_node->parent_l_lk = NULL;
        
        return new_node;
    }
}

bool is_city_and_field_tile (unsigned short tile_vram_id)
{
	return (
		tile_vram_id == 15 // city with field
		|| tile_vram_id == 16 // //
		|| tile_vram_id == 17 // //
		|| tile_vram_id == 18 // //
		|| tile_vram_id == 19 // //
		|| tile_vram_id == 20 // //
		|| tile_vram_id == 21 // //
		|| tile_vram_id == 22 // //
		|| tile_vram_id == 24 // //
		|| tile_vram_id == 25 // //
	);
}
bool valid_adj_for_field_node (unsigned short adj_tile_vram_id)
{
	return (
		tile_vram_description[adj_tile_vram_id] == FIELD
		|| adj_tile_vram_id == 15 // city with field
		|| adj_tile_vram_id == 16 // //
		|| adj_tile_vram_id == 17 // //
		|| adj_tile_vram_id == 18 // //
		|| adj_tile_vram_id == 19 // //
		|| adj_tile_vram_id == 20 // //
		|| adj_tile_vram_id == 21 // //
		|| adj_tile_vram_id == 22 // //
		|| adj_tile_vram_id == 24 // //
		|| adj_tile_vram_id == 25 // //
		|| tile_vram_description[adj_tile_vram_id] == GARDEN
		|| tile_vram_description[adj_tile_vram_id] == CHURCH
	);
}

void create_field_nodes (unsigned short *cur_car_tile_map_asm_id, COORD_2D curr_tile_coord_wo_wrap,
                        GAME_FEATURE_NODE_ptr *new_nodes, u32 number_new_nodes)
{
    // u32 number_new_nodes =4;
	// GAME_FEATURE_NODE_ptr new_nodes[number_new_nodes];
	// new_nodes[0] = NULL;
	// new_nodes[1] = NULL;
	// new_nodes[2] = NULL;
	// new_nodes[3] = NULL;

	int iter_col, iter_r, node_idx=0;

	for (iter_r = 0; iter_r < 3; iter_r++)
	{
		for (iter_col=0; iter_col<3; iter_col++)
		{
			unsigned short  tile_vram_id = cur_car_tile_map_asm_id[iter_r*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
			COORD_2D car_coord;
			map_tile_to_ctile(curr_tile_coord_wo_wrap.x, curr_tile_coord_wo_wrap.y, &car_coord.x, &car_coord.y);
			COORD_2D node_coord;
			if (iter_r==0 && iter_col==0) // tl tile
			{
				node_coord.x=car_coord.x*2;
				node_coord.y=car_coord.y*2;
			}
			else if (iter_r==0 && iter_col==2) // tr tile
			{
				node_coord.x=car_coord.x*2+1;
				node_coord.y=car_coord.y*2;
			}
			else if (iter_r==2 && iter_col==0) // bl tile
			{
				node_coord.x=car_coord.x*2;
				node_coord.y=car_coord.y*2+1;
			}
			else if (iter_r==2 && iter_col==2) // br tile
			{
				node_coord.x=car_coord.x*2+1;
				node_coord.y=car_coord.y*2+1;
			}
			
				// middle tile of cartilemap for checking later
			unsigned short mid_tile = cur_car_tile_map_asm_id[1*3 + 1]+CAR_TILE_OFFSET_IN_VRAM;

			// ===
			// create nodes
			
			// only create/check node only at the corner
			if ((iter_r==0 && iter_col==0)
				|| (iter_r==0 && iter_col==2)
				|| (iter_r==2 && iter_col==0)
				|| (iter_r==2 && iter_col==2))
			{
				if (node_idx<number_new_nodes-1
					&& new_nodes[node_idx]!=NULL)
				{
					node_idx=node_idx+1;	
				}

				switch (tile_vram_id)
				{
					case 26: // GARDEN == FIELD
					case 27: // CHURCH == FIELD
					case 2: // FIELD, the only field type tile.
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						
						// checking on the top side
						if ((iter_r == 2 && iter_col==0) 
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (!valid_adj_for_field_node(top_tile))
							{
								new_nodes[node_idx]->child_top_lk= &end_node;
							}
						}

						// checking on the right side
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 2 && iter_col==0)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							)
						{
							unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
							if (!valid_adj_for_field_node(r_tile))
							{
								new_nodes[node_idx]->child_r_lk= &end_node;
							}
						}

						// checking on the bot side
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 0 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (!valid_adj_for_field_node(bot_tile))
							{
								new_nodes[node_idx]->child_bot_lk= &end_node;
							}
						}

						// checking on the left side
						if ((iter_r == 0 && iter_col==2) 
							|| (iter_r == 1 && iter_col==2)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							)
						{
							unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
							if (!valid_adj_for_field_node(l_tile))
							{
								new_nodes[node_idx]->child_l_lk= &end_node;
							}
						}
						break;
					case 23: // ONLY CITY (all open)
					case 14: // ONLY CITY (all open)
						// checking the middle tile of the cartilemap
						// unsigned short mid_tile = cur_car_tile_map_asm_id[1*3 + 1]+CAR_TILE_OFFSET_IN_VRAM;
						if (tile_vram_description[mid_tile]!=CITY)
						{
							// According to carcassonne tile map rule,
							// 1. the position of this tile should either be @
							// cartilemap corners or
							// cartile map edge middle.
							// 2. this city tile is ~ field node/tile
							new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
							new_nodes[node_idx]->child_top_lk=&end_node;
							new_nodes[node_idx]->child_r_lk=&end_node;
							new_nodes[node_idx]->child_bot_lk=&end_node;
							new_nodes[node_idx]->child_l_lk=&end_node;

							// check open/end dir condition 
							unsigned short same_row_right_tile = cur_car_tile_map_asm_id[iter_r*3 + 2]+CAR_TILE_OFFSET_IN_VRAM;
							unsigned short same_row_left_tile = cur_car_tile_map_asm_id[iter_r*3 + 0]+CAR_TILE_OFFSET_IN_VRAM;
							unsigned short same_col_top_tile = cur_car_tile_map_asm_id[0*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							unsigned short same_col_bot_tile = cur_car_tile_map_asm_id[2*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
								// tile position @ cartilemap corner
							if (iter_r==0 && iter_col==0)
							{
								// tl corner
								if (is_city_and_field_tile(same_row_right_tile))
								{
									new_nodes[node_idx]->child_r_lk=NULL;
								}
								if (is_city_and_field_tile(same_col_bot_tile))
								{
									new_nodes[node_idx]->child_bot_lk=NULL;
								}
							}
							if (iter_r==0 && iter_col==2)
							{
								// tr corner
								if (is_city_and_field_tile(same_row_left_tile))
								{
									new_nodes[node_idx]->child_l_lk=NULL;
								}
								if (is_city_and_field_tile(same_col_bot_tile))
								{
									new_nodes[node_idx]->child_bot_lk=NULL;
								}
							}
							if (iter_r==2 && iter_col==2)
							{
								// br corner
								if (is_city_and_field_tile(same_row_left_tile))
								{
									new_nodes[node_idx]->child_l_lk=NULL;
								}
								if (is_city_and_field_tile(same_col_top_tile))
								{
									new_nodes[node_idx]->child_top_lk=NULL;
								}
							}
							if (iter_r==2 && iter_col==0)
							{
								// bl corner
								if (is_city_and_field_tile(same_row_right_tile))
								{
									new_nodes[node_idx]->child_r_lk=NULL;
								}
								if (is_city_and_field_tile(same_col_top_tile))
								{
									new_nodes[node_idx]->child_top_lk=NULL;
								}
							}
							if((iter_r==0 && iter_col==1)
								|| (iter_r==2 && iter_col==1)
								)
							{
								// middle t/b edge
								if (is_city_and_field_tile(same_row_right_tile)
									|| is_city_and_field_tile(same_row_left_tile)
									)
								{
									new_nodes[node_idx]->child_r_lk=NULL;
									new_nodes[node_idx]->child_l_lk=NULL;
								}
							}
							if((iter_r==1 && iter_col==0)
								|| (iter_r==1 && iter_col==2)
								)
							{
								// middle l/r edge
								if (is_city_and_field_tile(same_col_top_tile)
									|| is_city_and_field_tile(same_col_bot_tile)
									)
								{
									new_nodes[node_idx]->child_top_lk=NULL;
									new_nodes[node_idx]->child_bot_lk=NULL;
								}
							}	
						}
						break;
					case 15: // city+filed, field open r&bot
							// According to carcassonne graphic tile rule,
							// this type of tile ONLY @ cartilemap corners
					case 19:
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						new_nodes[node_idx]->child_top_lk=&end_node;
						new_nodes[node_idx]->child_l_lk=&end_node;
						// check adj tile along the field open dir
							// right dir
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 2 && iter_col==0)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							)
						{
							unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[r_tile]==STREET)
							{
								new_nodes[node_idx]->child_r_lk= &end_node;
							}
						}
							// the bot dir
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 0 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[bot_tile]==STREET)
							{
								new_nodes[node_idx]->child_bot_lk= &end_node;
							}
						}

						// check the middle tile of cartilemap,
						// if the middle is street/field/garden/church,
						// one/both of the city side of this tile will be open for field connection
						if ( 
							tile_vram_description[mid_tile]== STREET
							|| tile_vram_description[mid_tile]== GARDEN
							|| tile_vram_description[mid_tile]== CHURCH
							|| tile_vram_description[mid_tile]== FIELD
							)
						{
							// city side @ t/l side
							if (iter_r==0 && iter_col==0)
							{
								// position tl corner
								// all city side must stay as `end_node`
							}
							if (iter_r==0 && iter_col==2)
							{
								// position tr corner
								new_nodes[node_idx]->child_l_lk=NULL;
							}
							if (iter_r==2 && iter_col==0)
							{
								// pos bl corner
								new_nodes[node_idx]->child_top_lk=NULL;
							}
							if (iter_r==2 && iter_col==2)
							{
								// pos br
								// ? This not happends according to carcassonne graphic tile rule
								new_nodes[node_idx]->child_top_lk=NULL;
								new_nodes[node_idx]->child_l_lk=NULL;
							}
						}
						break;
					case 16: // city+filed, field open bot&l
							// According to carcassonne graphic tile rule,
							// this type of tile ONLY @ cartilemap corners
					case 20:
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						new_nodes[node_idx]->child_top_lk=&end_node;
						new_nodes[node_idx]->child_r_lk=&end_node;
						// check adj tile along the field open dir
							// checking on the left side
						if ((iter_r == 0 && iter_col==2) 
							|| (iter_r == 1 && iter_col==2)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							)
						{
							unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[l_tile]==STREET)
							{
								new_nodes[node_idx]->child_l_lk= &end_node;
							}
						}
							// the bot dir
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 0 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[bot_tile]==STREET)
							{
								new_nodes[node_idx]->child_bot_lk= &end_node;
							}
						}

						// check the middle tile of cartilemap,
						// if the middle is street/field/garden/church,
						// one/both of the city side of this tile will be open for field connection
						if (tile_vram_description[mid_tile]== STREET
							|| tile_vram_description[mid_tile]== GARDEN
							|| tile_vram_description[mid_tile]== CHURCH
							|| tile_vram_description[mid_tile]== FIELD
							)
						{
							// city side @ t/r side
							if (iter_r==0 && iter_col==0)
							{
								// position tl corner
								new_nodes[node_idx]->child_r_lk=NULL;
							}
							if (iter_r==0 && iter_col==2)
							{
								// position tr corner
								// nothing
							}
							if (iter_r==2 && iter_col==0)
							{
								// pos bl corner
								// ? This not happends according to carcassonne graphic tile rule
								new_nodes[node_idx]->child_top_lk=NULL;
								new_nodes[node_idx]->child_r_lk=NULL;
							}
							if (iter_r==2 && iter_col==2)
							{
								// pos br
								new_nodes[node_idx]->child_top_lk=NULL;
							}
						}
						break;
					case 17: // city+filed, field open t&l
							// According to carcassonne graphic tile rule,
							// this type of tile ONLY @ cartilemap corners
					case 21:
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						new_nodes[node_idx]->child_r_lk=&end_node;
						new_nodes[node_idx]->child_bot_lk=&end_node;
						// check adj tile along the field open dir
							// checking on the left side
						if ((iter_r == 0 && iter_col==2) 
							|| (iter_r == 1 && iter_col==2)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							)
						{
							unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[l_tile]==STREET)
							{
								new_nodes[node_idx]->child_l_lk= &end_node;
							}
						}
						// checking on the top side
						if ((iter_r == 2 && iter_col==0) 
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[top_tile]==STREET)
							{
								new_nodes[node_idx]->child_top_lk= &end_node;
							}
						}

						// check the middle tile of cartilemap,
						// if the middle is street/field/garden/church,
						// one/both of the city side of this tile will be open for field connection
						if (tile_vram_description[mid_tile]== STREET
							|| tile_vram_description[mid_tile]== GARDEN
							|| tile_vram_description[mid_tile]== CHURCH
							|| tile_vram_description[mid_tile]== FIELD
							)
						{
							// city side @ r&b side
							if (iter_r==0 && iter_col==0)
							{
								// position tl corner
								// ? This not happends according to carcassonne graphic tile rule
								new_nodes[node_idx]->child_r_lk=NULL;
								new_nodes[node_idx]->child_bot_lk=NULL;
							}
							if (iter_r==0 && iter_col==2)
							{
								// position tr corner
								new_nodes[node_idx]->child_bot_lk=NULL;
							}
							if (iter_r==2 && iter_col==0)
							{
								// pos bl corner
								new_nodes[node_idx]->child_r_lk=NULL;
							}
							if (iter_r==2 && iter_col==2)
							{
								// pos br
								// nothing
							}
						}
						break;
					case 18: // city+filed, field open t&r
							// According to carcassonne graphic tile rule,
							// this type of tile ONLY @ cartilemap corners
					case 22:
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						new_nodes[node_idx]->child_l_lk=&end_node;
						new_nodes[node_idx]->child_bot_lk=&end_node;
						// check adj tile along the field open dir
							// right dir
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 2 && iter_col==0)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							)
						{
							unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[r_tile]==STREET)
							{
								new_nodes[node_idx]->child_r_lk= &end_node;
							}
						}
						// checking on the top side
						if ((iter_r == 2 && iter_col==0) 
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[top_tile]==STREET)
							{
								new_nodes[node_idx]->child_top_lk= &end_node;
							}
						}

						// check the middle tile of cartilemap,
						// if the middle is street/field/garden/church,
						// one/both of the city side of this tile will be open for field connection
						if (tile_vram_description[mid_tile]== STREET
							|| tile_vram_description[mid_tile]== GARDEN
							|| tile_vram_description[mid_tile]== CHURCH
							|| tile_vram_description[mid_tile]== FIELD
							)
						{
							// city side @ b&l side
							if (iter_r==0 && iter_col==0)
							{
								// position tl corner
								new_nodes[node_idx]->child_bot_lk=NULL;
							}
							if (iter_r==0 && iter_col==2)
							{
								// position tr corner
								// ? This not happends according to carcassonne graphic tile rule
								new_nodes[node_idx]->child_bot_lk=NULL;
								new_nodes[node_idx]->child_l_lk=NULL;
							}
							if (iter_r==2 && iter_col==0)
							{
								// pos bl corner
								// nothing	
							}
							if (iter_r==2 && iter_col==2)
							{
								// pos br
								new_nodes[node_idx]->child_l_lk=NULL;
							}
						}
						break;
					case 24: // a strand of field in the middle
							// this tile always @ cartilemap corner positions.
					case 25:
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						new_nodes[node_idx]->child_top_lk=&end_node;
						new_nodes[node_idx]->child_r_lk=&end_node;
						new_nodes[node_idx]->child_bot_lk=&end_node;
						new_nodes[node_idx]->child_l_lk=&end_node;
						
						// Base on the position, the city side will be opened 
						// to connect to the field
						if (iter_r==0 && iter_col==0)
						{
							// position tl corner
							// ? according to carcassonne graphic tile rule: 
							//  only happens for case 25
							new_nodes[node_idx]->child_bot_lk=NULL;
							new_nodes[node_idx]->child_r_lk=NULL;
						}
						if (iter_r==0 && iter_col==2)
						{
							// position tr corner
							// ? according to carcassonne graphic tile rule: 
							//  only happens for case 24
							new_nodes[node_idx]->child_bot_lk=NULL;
							new_nodes[node_idx]->child_l_lk=NULL;
						}
						if (iter_r==2 && iter_col==0)
						{
							// pos bl corner
							// ? according to carcassonne graphic tile rule: 
							//  only happens for case 24
							new_nodes[node_idx]->child_top_lk=NULL;
							new_nodes[node_idx]->child_r_lk=NULL;
						}
						if (iter_r==2 && iter_col==2)
						{
							// pos br
							// ? according to carcassonne graphic tile rule: 
							//  only happens for case 25
							new_nodes[node_idx]->child_top_lk=NULL;
							new_nodes[node_idx]->child_l_lk=NULL;
						}
						break;
					default:
						// do nothing = no new node is created

				}
			}			
		}
	}
    
}

GAME_FEATURE_NODE_ptr find_node (GAME_FEATURE_NODE_ptr feature_root, GAME_FEATURE_NODE_ptr new_node, DIRECTION* child_direction)
{
    // return NULL if not found suitable position for the new_node,
    // otherwuse return the node pointer where the new node can be linked to.

    // check the current node, before moving on
    if(feature_root == NULL || feature_root->game_feature == END_FEATURE)
    {
        return NULL;
    }

    if(
        adj_top_coord(feature_root).x == new_node->tx 
        && adj_top_coord(feature_root).y == new_node->ty
        && feature_root->child_top_lk==NULL
        && feature_root->parent_top_lk==NULL
        && new_node->parent_bot_lk==NULL
        && new_node->child_bot_lk==NULL
        )
    {
        *child_direction = TOP;
        return feature_root;
    }

    if(
        adj_right_coord(feature_root).x == new_node->tx 
        && adj_right_coord(feature_root).y == new_node->ty
        && feature_root->child_r_lk==NULL
        && feature_root->parent_r_lk==NULL
        && new_node->parent_l_lk==NULL
        && new_node->child_l_lk==NULL
        )
    {
        *child_direction = RIGHT;
        return feature_root;
    }

    if(
        adj_bot_coord(feature_root).x == new_node->tx 
        && adj_bot_coord(feature_root).y == new_node->ty
        && feature_root->child_bot_lk==NULL
        && feature_root->parent_bot_lk==NULL
        && new_node->parent_top_lk==NULL
        && new_node->child_top_lk==NULL
        )
    {
        *child_direction = BOT;
        return feature_root;
    }

    if(
        adj_left_coord(feature_root).x == new_node->tx 
        && adj_left_coord(feature_root).y == new_node->ty
        && feature_root->child_l_lk==NULL
        && feature_root->parent_l_lk==NULL
        && new_node->parent_r_lk==NULL
        && new_node->child_r_lk==NULL
        )
    {
        *child_direction = LEFT;
        return feature_root;
    }

    // moving on to check all the branches
    GAME_FEATURE_NODE_ptr result;
    result = find_node(feature_root->child_top_lk, new_node, child_direction);
    if (result != NULL)
    {
        return result;
    }
    result = find_node(feature_root->child_r_lk, new_node, child_direction);
    if (result != NULL)
    {
        return result;
    }
    result = find_node(feature_root->child_l_lk, new_node, child_direction);
    if (result != NULL)
    {
        return result;
    }
    result = find_node(feature_root->child_bot_lk, new_node, child_direction);
    if (result != NULL)
    {
        return result;
    }
    return result;
}


GAME_FEATURE_NODE_ptr insert_node (GAME_FEATURE_NODE_ptr feature_root, GAME_FEATURE_NODE_ptr new_node)
{
    // return NULL if insert node is unsuccessful, because the new node does not belong to this feature,
    // otherwise return the root of feature where the new node is added.
    DIRECTION child_direction_new_node = NA_DIR;
    GAME_FEATURE_NODE_ptr location_new_node = NULL;
    location_new_node = find_node(feature_root, new_node, &child_direction_new_node);

    if (location_new_node == NULL)
    {
        return NULL;
    }
    else
    {
        switch(child_direction_new_node)
        {
            case TOP:
                // link the new node to the feature structure
                location_new_node->child_top_lk = new_node;
                // register the parent address and its direction inside the new_node
                new_node->parent_bot_lk = location_new_node;
                break;
            case RIGHT:
                location_new_node->child_r_lk = new_node;
                new_node->parent_l_lk = location_new_node;
                break;
            case BOT:
                location_new_node->child_bot_lk = new_node;
                new_node->parent_top_lk = location_new_node;
                break;
            case LEFT:
                location_new_node->child_l_lk = new_node;
                new_node->parent_r_lk = location_new_node;
                break;
            default: // indicate ERROR
                return NULL;

        }
        return feature_root;
    }
}

void insert_nodes_into_existent_ftrs (GAME_FEATURE_NODE_START* ftr_game_array, u16 ftr_game_array_sz, 
										GAME_FEATURE_NODE_ptr* new_nodes_array, u16 new_node_array_sz)
{
	// if nodes in new_nodes_array are inserted successfully, they are deleted
	// otherwise, they are kept.

	int fts_iter, new_node_iter=0;
	for (fts_iter=0; fts_iter < ftr_game_array_sz; fts_iter++)
	{
		// reference: [multiple expression in for-loop condition](https://stackoverflow.com/questions/16859029/multiple-conditions-in-a-c-for-loop)
		for (new_node_iter=0; new_node_iter<new_node_array_sz; new_node_iter++)
		{
			// bool node_exist (GAME_FEATURE_NODE_ptr feature_root, GAME_FEATURE_NODE_ptr new_node);
			if (new_nodes_array[new_node_iter]!=NULL && (~node_exist(ftr_game_array[fts_iter].root, new_nodes_array[new_node_iter])))
			{
				if (ftr_game_array[fts_iter].root == NULL)
				{
					
						ftr_game_array[fts_iter].root = new_nodes_array[new_node_iter];
						new_nodes_array[new_node_iter]=NULL;
					
				}
				else
				{
					// GAME_FEATURE_NODE_ptr insert_node (GAME_FEATURE_NODE_ptr feature_root, GAME_FEATURE_NODE_ptr new_node);
					GAME_FEATURE_NODE_ptr insert_res;
					insert_res=insert_node(ftr_game_array[fts_iter].root, new_nodes_array[new_node_iter]);
					if (insert_res!=NULL)
					{
						// void finish_features_linking (GAME_FEATURE_NODE_ptr new_node, GAME_FEATURE_NODE_ptr feature_root);
						finish_features_linking(new_nodes_array[new_node_iter], ftr_game_array[fts_iter].root);
						new_nodes_array[new_node_iter]=NULL;
					}
					
				}
			}		
		}
	}
}

GAME_FEATURE_NODE_ptr delete_whole_feature (GAME_FEATURE_NODE_ptr feature_root)
{
    // must delete from leaf-node to root
    if(feature_root == NULL || feature_root->game_feature == END_FEATURE)
    {
        return NULL;
    }

    // if (feature_root->parent_top_lk == NULL)
    // {
        // the corresponding child direction might not NULL
        // = search in that direction
        feature_root->child_top_lk=delete_whole_feature(feature_root->child_top_lk);
    // }
    
    // if (feature_root->parent_r_lk == NULL)
    // {
        feature_root->child_r_lk=delete_whole_feature(feature_root->child_r_lk);
    // }

    // if (feature_root->parent_bot_lk == NULL)
    // {
        feature_root->child_bot_lk=delete_whole_feature(feature_root->child_bot_lk);
    // }

    // if (feature_root->parent_l_lk == NULL)
    // {
        feature_root->child_l_lk=delete_whole_feature(feature_root->child_l_lk);
    // }

    // before delete the node, must make sure that all of links to it from any exisitent parents are null, 
    // otherwise free() might be applied twice on the alread-freed node
    if(feature_root->parent_top_lk!=NULL)
    {
        feature_root->parent_top_lk->child_bot_lk = NULL;
    }
    if(feature_root->parent_r_lk!=NULL)
    {
        feature_root->parent_r_lk->child_l_lk = NULL;
    }
    if(feature_root->parent_bot_lk!=NULL)
    {
        feature_root->parent_bot_lk->child_top_lk = NULL;
    }
    if(feature_root->parent_l_lk!=NULL)
    {
        feature_root->parent_l_lk->child_r_lk = NULL;
    }

    
    free(feature_root);   
    return NULL;
}

void delete_node (GAME_FEATURE_NODE_ptr node)
{
    // free() returns void
    // IMPORTANT: if free() applied twice on the same address -> UB (undefined behavior ~ program might continue/ freeze/ crashes = bad practice).
    // referece: https://www.reddit.com/r/cprogramming/comments/1cebu9x/c_calling_free_twice/
    // but if free(NULL) -> ok!
    free(node);
}

void finish_features_linking (GAME_FEATURE_NODE_ptr new_node, GAME_FEATURE_NODE_ptr feature_root)
{
    if(feature_root == NULL || feature_root->game_feature == END_FEATURE)
    {
        return;
    }

    finish_features_linking(new_node, feature_root->child_top_lk);
    finish_features_linking(new_node, feature_root->child_r_lk);
    finish_features_linking(new_node, feature_root->child_bot_lk);
    finish_features_linking(new_node, feature_root->child_l_lk);
    
    if(adj_top_coord(new_node).x == feature_root->tx 
        && adj_top_coord(new_node).y == feature_root->ty
        && new_node->parent_top_lk == NULL
        && new_node->child_top_lk == NULL
        && feature_root->child_bot_lk == NULL
        && feature_root->parent_bot_lk == NULL
            )
        {
            new_node->parent_top_lk = feature_root;
            feature_root->child_bot_lk = new_node;
            return;
        }

    if(adj_right_coord(new_node).x == feature_root->tx 
        && adj_right_coord(new_node).y == feature_root->ty
        && new_node->parent_r_lk == NULL
        && new_node->child_r_lk == NULL
        && feature_root->child_l_lk==NULL
        && feature_root->parent_l_lk==NULL
            )
        {
            new_node->parent_r_lk = feature_root;
            feature_root->child_l_lk = new_node;
            return;
        }

    if(adj_bot_coord(new_node).x == feature_root->tx 
        && adj_bot_coord(new_node).y == feature_root->ty
        && new_node->parent_bot_lk == NULL
        && new_node->child_bot_lk == NULL
        && feature_root->child_top_lk==NULL
        && feature_root->parent_top_lk==NULL
            )
        {
            new_node->parent_bot_lk = feature_root;
            feature_root->child_top_lk = new_node;
            return;
        }

    if(adj_left_coord(new_node).x == feature_root->tx 
        && adj_left_coord(new_node).y == feature_root->ty
        && new_node->parent_l_lk == NULL
        && new_node->child_l_lk == NULL
        && feature_root->child_r_lk==NULL
        && feature_root->parent_r_lk==NULL
            )
        {
            new_node->parent_l_lk = feature_root;
            feature_root->child_r_lk = new_node;
            return;
        }

}


GAME_FEATURE_NODE_ptr merging_features (GAME_FEATURE_NODE_ptr feature_root_ref, GAME_FEATURE_NODE_ptr feature_root_2)
{
    // return NULL, if no merge is done.
    // return pointer to the merged feature root, if merge is done

    if(feature_root_2 == NULL || feature_root_2->game_feature == END_FEATURE)
    {
        return NULL;
    }

    // start checking at the leaf-node of feature_root_2 against feature_root_ref
    merging_features(feature_root_ref, feature_root_2->child_top_lk);
    merging_features(feature_root_ref, feature_root_2->child_r_lk);
    merging_features(feature_root_ref, feature_root_2->child_l_lk);
    merging_features(feature_root_ref, feature_root_2->child_bot_lk);
        // at the current leaf-node, find its location in feature_root_ref
    DIRECTION child_direction_new_node = NA_DIR;
    GAME_FEATURE_NODE_ptr location_new_node = NULL;
// GAME_FEATURE_NODE_ptr find_node (GAME_FEATURE_NODE_ptr feature_root, GAME_FEATURE_NODE_ptr new_node, DIRECTION* child_direction)
    location_new_node = find_node(feature_root_ref, feature_root_2, &child_direction_new_node);

    if(location_new_node != NULL)
    {
        // node can be merged,
        switch(child_direction_new_node)
        {

            case TOP:
                if(
                    feature_root_2->child_bot_lk==NULL 
                    || feature_root_2->child_bot_lk->game_feature!=END_FEATURE
                    )
                {
                    // we do not care that the parent lk exists,
                    // because we check the position based on the carcasonne rule adjacent and match, 
                    // therefore no two different carcassonne tiles can be adjacent and match to the same tile at the same postion
                    
                    // start insert/link the new node to the feature structure
                    location_new_node->child_top_lk = feature_root_2;
                    // register the parent address and its direction inside the new_node
                    feature_root_2->parent_bot_lk = location_new_node;
                    // null the child in the opposite of found direction to null, 
                    // because it already has a parent in that direction
                    feature_root_2->child_bot_lk = NULL;
                    // null the existent parent lks of current node except the newly added parent direction, to avoid loop inside the structure
                        // 1 lk between two node defined by 1 parent lk (from child) and 1 child lk (from parent)
                    if (feature_root_2->parent_top_lk!=NULL)
                    {
                        feature_root_2->parent_top_lk->child_bot_lk = NULL;
                        feature_root_2->parent_top_lk = NULL;
                    }
                    if (feature_root_2->parent_r_lk!=NULL)
                    {
                        feature_root_2->parent_r_lk->child_l_lk = NULL;
                        feature_root_2->parent_r_lk = NULL;
                    }
                    if  (feature_root_2->parent_l_lk != NULL)
                    {
                        feature_root_2->parent_l_lk->child_r_lk = NULL;
                        feature_root_2->parent_l_lk = NULL;
                    }
                    // finish_features_linking (GAME_FEATURE_NODE_ptr new_node, GAME_FEATURE_NODE_ptr feature_root)
                    finish_features_linking(feature_root_2, feature_root_ref);
                    return feature_root_ref;
                }     
                break;
            case RIGHT:
                if(
                    (feature_root_2->child_l_lk==NULL
                    || feature_root_2->child_l_lk->game_feature!=END_FEATURE)
                     
                    )
                {
                    // NO NEED FOR THIS CHECK,
                    // IN REALITY IT CAN NOT HAPPEN, it is taken care by the `find_node`
                    // if (location_new_node->child_r_lk==NULL &&
                    // location_new_node->parent_r_lk==NULL)
                    // {
                        location_new_node->child_r_lk = feature_root_2;
                        feature_root_2->parent_l_lk = location_new_node;
                        // null the child in the opposite of found direction to null
                        feature_root_2->child_l_lk = NULL;
                        // null the existent parent lks of current node except the newly added parent direction, to avoid loop inside the structure
                        if(feature_root_2->parent_top_lk != NULL)
                        {
                            feature_root_2->parent_top_lk->child_bot_lk = NULL;
                            feature_root_2->parent_top_lk = NULL;
                        }
                        if (feature_root_2->parent_r_lk != NULL)
                        {
                            feature_root_2->parent_r_lk->child_l_lk = NULL;
                            feature_root_2->parent_r_lk = NULL;
                        }
                        if (feature_root_2->parent_bot_lk != NULL)
                        {
                            feature_root_2->parent_bot_lk->child_top_lk = NULL;
                            feature_root_2->parent_bot_lk = NULL;
                        }
                        // finish_features_linking (GAME_FEATURE_NODE_ptr new_node, GAME_FEATURE_NODE_ptr feature_root)
                        finish_features_linking(feature_root_2, feature_root_ref);
                    // }
                    
                    return feature_root_ref;
                }
                break;
            case BOT:
                if(
                    feature_root_2->child_top_lk==NULL
                    || feature_root_2->child_top_lk->game_feature!=END_FEATURE
                    )
                {
                    location_new_node->child_bot_lk = feature_root_2;
                    feature_root_2->parent_top_lk = location_new_node;
                    // null the child in the opposite of found direction to null
                    feature_root_2->child_top_lk = NULL;
                    // null the existent parent lks of current node except the newly added parent direction, to avoid loop inside the structure
                    if (feature_root_2->parent_r_lk != NULL)
                    {
                        feature_root_2->parent_r_lk->child_l_lk = NULL;
                        feature_root_2->parent_r_lk = NULL;
                    }
                    if (feature_root_2->parent_bot_lk != NULL)
                    {
                        feature_root_2->parent_bot_lk->child_top_lk = NULL;
                        feature_root_2->parent_bot_lk = NULL;
                    }
                    if (feature_root_2->parent_l_lk != NULL)
                    {
                        feature_root_2->parent_l_lk->child_r_lk = NULL;
                        feature_root_2->parent_l_lk = NULL;
                    }
                    // finish_features_linking (GAME_FEATURE_NODE_ptr new_node, GAME_FEATURE_NODE_ptr feature_root)
                    finish_features_linking(feature_root_2, feature_root_ref);
                
                    return feature_root_ref;
                }
                
                break;
            case LEFT:
                if(
                    feature_root_2->child_r_lk==NULL
                    || feature_root_2->child_r_lk->game_feature!=END_FEATURE
                    )
                {
                    location_new_node->child_l_lk = feature_root_2;
                    feature_root_2->parent_r_lk = location_new_node;
                    // null the child in the opposite of found direction to null
                    feature_root_2->child_r_lk = NULL;
                    // null the existent parent lks of current node except the newly added parent direction, to avoid loop inside the structure
                    if (feature_root_2->parent_top_lk != NULL)
                    {
                        feature_root_2->parent_top_lk->child_bot_lk = NULL;
                        feature_root_2->parent_top_lk = NULL;
                    }
                    if (feature_root_2->parent_bot_lk != NULL)
                    {
                        feature_root_2->parent_bot_lk->child_top_lk = NULL;
                        feature_root_2->parent_bot_lk = NULL;
                    }
                    if (feature_root_2->parent_l_lk != NULL)
                    {
                        feature_root_2->parent_l_lk->child_r_lk = NULL;
                        feature_root_2->parent_l_lk = NULL;
                    }
                    // finish_features_linking (GAME_FEATURE_NODE_ptr new_node, GAME_FEATURE_NODE_ptr feature_root)
                    finish_features_linking(feature_root_2, feature_root_ref);
                
                    return feature_root_ref;
                }
                break;
            default: // indicate ERROR
                return NULL;
            
        }
        return NULL;

    }
    
}

void check_all_merge_possibilities (GAME_FEATURE_NODE_START* ftr_game_array, u16 ftr_game_array_size)
{
	// merge, delete merged features
	// 	it does not cover all the possibility	
	// -> Probably SOL 1: 
	// a track variable whose value is increased 1 whenever 1 succesfful merge occur,
	// because if 1 successful merge = + 1 mergeable possibility for other exisiting features.
	// the process stop ONLY when track variable is 0, it is begin with 1 = at the begining, there is always 1 possibility that there is 1 merge exists.
	int merg_possibility = 1;
	int fts_iter_ref=0, fts_iter=0;
	while (merg_possibility>0)
	{
		for (fts_iter_ref=0; fts_iter_ref<ftr_game_array_size; fts_iter_ref++)
		{
			for (fts_iter=0; fts_iter<ftr_game_array_size; fts_iter++)
			{
				if (fts_iter_ref!=fts_iter)
				{
					if (ftr_game_array[fts_iter_ref].root!=NULL)
					{
						if (ftr_game_array[fts_iter].root!=NULL)
						{
							
							// GAME_FEATURE_NODE_ptr merging_features_debug (GAME_FEATURE_NODE_ptr feature_root_ref, GAME_FEATURE_NODE_ptr feature_root_2, unsigned char* debug_merg_tid, DIRECTION* debug_merg_dir, unsigned char* mrg_order);
							GAME_FEATURE_NODE_ptr merge_res;
							merge_res=merging_features(ftr_game_array[fts_iter_ref].root, ftr_game_array[fts_iter].root);
							if (merge_res!=NULL)
							{
								ftr_game_array[fts_iter].root=NULL;
								merg_possibility= merg_possibility+1;
							}
							else
							{
								// nothing
							}
						}
						else
						{
							// nothing
						}
					
					}
					else
					{
						break;
					}
				}
				
			}
		}
		merg_possibility= merg_possibility-1;
	}

	return;
}

bool check_all_merge_possibilities_for_fields (GAME_FEATURE_NODE_START* ftr_game_array, u16 ftr_game_array_size, u32* merg_flg_arr)
{
	// merge, delete merged features
	// 	it does not cover all the possibility	
	// -> Probably SOL 1: 
	// a track variable whose value is increased 1 whenever 1 succesfful merge occur,
	// because if 1 successful merge = + 1 mergeable possibility for other exisiting features.
	// the process stop ONLY when track variable is 0, it is begin with 1 = at the begining, there is always 1 possibility that there is 1 merge exists.
	int merg_possibility = 1;
	int fts_iter_ref=0, fts_iter=0;
	bool merg_res = false;
	while (merg_possibility>0)
	{
		for (fts_iter_ref=0; fts_iter_ref<ftr_game_array_size; fts_iter_ref++)
		{
			for (fts_iter=0; fts_iter<ftr_game_array_size; fts_iter++)
			{
				if (fts_iter_ref!=fts_iter)
				{
					if (ftr_game_array[fts_iter_ref].root!=NULL)
					{
						if (ftr_game_array[fts_iter].root!=NULL)
						{
							if (merg_flg_arr[fts_iter_ref]==1
								&& merg_flg_arr[fts_iter]==1)
							{
								// GAME_FEATURE_NODE_ptr merging_features_debug (GAME_FEATURE_NODE_ptr feature_root_ref, GAME_FEATURE_NODE_ptr feature_root_2, unsigned char* debug_merg_tid, DIRECTION* debug_merg_dir, unsigned char* mrg_order);
								GAME_FEATURE_NODE_ptr merge_res;
								merge_res=merging_features(ftr_game_array[fts_iter_ref].root, ftr_game_array[fts_iter].root);
								if (merge_res!=NULL)
								{
									ftr_game_array[fts_iter].root=NULL;
									merg_possibility= merg_possibility+1;
									merg_res = true;
								}
								else
								{
									// nothing
								}
							}	
							
						}
						else
						{
							// nothing
						}
					
					}
					else
					{
						break;
					}
				}
				
			}
		}
		merg_possibility= merg_possibility-1;
	}

	return merg_res;
}

bool feature_min_max_coord (GAME_FEATURE_NODE_ptr feature_root, MIN_OR_MAX comp_info, COORD_2D* result, s32* cnt)
{
    if (feature_root==NULL || feature_root->game_feature==END_FEATURE)
    {
        return false;
    }
    
    feature_min_max_coord(feature_root->child_top_lk, comp_info, result, cnt);
    feature_min_max_coord(feature_root->child_r_lk, comp_info, result, cnt);
    feature_min_max_coord(feature_root->child_bot_lk, comp_info, result, cnt);
    feature_min_max_coord(feature_root->child_l_lk, comp_info, result, cnt);

    if (*cnt==0)
    {   
        // first time encounter the feature node.
        // initialize the result with values relative to this feature
        result->x= feature_root->tx;
        result->y= feature_root->ty;
        *cnt = *cnt +1;
        return false;
    }

    if(comp_info==MIN)
    {
        if(feature_root->tx < result->x)
        {
            result->x= feature_root->tx;
        }
        if(feature_root->ty < result->y)
        {
            result->y= feature_root->ty;
        }
    }

    if(comp_info==MAX)
    {
        if(feature_root->tx > result->x)
        {
            result->x= feature_root->tx;
        }
        if(feature_root->ty > result->y)
        {
            result->y= feature_root->ty;
        }
    }

    return true;
}

void feature_report_per_cartilemap (GAME_FEATURE_NODE_ptr feature_root, u16* report_flag, 
                                 COORD_2D feature_min_coord, COORD_2D feature_max_coord)
{
    // result is return in the `report_flag`.
    // `report_flag` defined as:
		// 0xffff = no info
		// 0xTRBL; 1=end, 0=open
		// for example, 0x0000 = all sides are open; 0x1010= only T and B are open
    
    // the check for all tiles at each edge, 
    // if any of the tile on the same edge is open, 
    // then the feature per that cartilemap is open on that edge.
    // IMPORTNAT: this type of checking only works for feature per cartilemap !
    // not for checking the whole feature during the game. 
    if (feature_root==NULL || feature_root->game_feature==END_FEATURE)
    {
        return;
    }
    feature_report_per_cartilemap(feature_root->child_top_lk, report_flag, feature_min_coord, feature_max_coord);
    feature_report_per_cartilemap(feature_root->child_r_lk, report_flag, feature_min_coord, feature_max_coord);
    feature_report_per_cartilemap(feature_root->child_bot_lk, report_flag, feature_min_coord, feature_max_coord);
    feature_report_per_cartilemap(feature_root->child_l_lk, report_flag, feature_min_coord, feature_max_coord);

    // tiles on top = min y
    if (feature_root->ty==feature_min_coord.y)
    {
        if (feature_root->child_top_lk!=NULL)
        {
            if(feature_root->child_top_lk->game_feature==END_FEATURE)
            {
                // 0xTRBL; 1=end, 0=open 
                if (((*report_flag) & 0xf000)== 0xf000)
                {
                    // the first time, the flag is set
                    (*report_flag) = ((*report_flag) & 0x0fff) | 0x1000;
                }
                else
                {
                    (*report_flag) = (*report_flag) & 0x1fff;
                }
            }
        }
        else
        {
                // 0xTRBL; 1=end, 0=open
                if (((*report_flag) & 0xf000)== 0xf000)
                {
                    // the first time, the flag is set
                    (*report_flag) = ((*report_flag) & 0x0fff) | 0x0000;
                }
                else
                {
                    (*report_flag) = (*report_flag) & 0x0fff;
                }
        }        
    }

    // tiles on right = max x
    if (feature_root->tx==feature_max_coord.x)
    {
        if (feature_root->child_r_lk!=NULL)
        {
            if(feature_root->child_r_lk->game_feature==END_FEATURE)
            {
                // 0xTRBL; 1=end, 0=open 
                if (((*report_flag) & 0x0f00)== 0x0f00)
                {
                    // the first time, the flag is set
                    (*report_flag) = ((*report_flag) & 0xf0ff) | 0x0100;
                }
                else
                {
                    (*report_flag) = (*report_flag) & 0xf1ff;
                }
            }
        }
        else
        {
                // 0xTRBL; 1=end, 0=open 
                if (((*report_flag) & 0x0f00)== 0x0f00)
                {
                    // the first time, the flag is set
                    (*report_flag) = ((*report_flag) & 0xf0ff) | 0x0000;
                }
                else
                {
                    (*report_flag) = (*report_flag) & 0xf0ff;
                }
        }        
    }

    // tiles on bot = max y
    if (feature_root->ty==feature_max_coord.y)
    {
        if (feature_root->child_bot_lk!=NULL)
        {
            if(feature_root->child_bot_lk->game_feature==END_FEATURE)
            {
                // 0xTRBL; 1=end, 0=open 
                if (((*report_flag) & 0x00f0)== 0x00f0)
                {
                    // the first time, the flag is set
                    (*report_flag) = ((*report_flag) & 0xff0f) | 0x0010;
                }
                else
                {
                    (*report_flag) = (*report_flag) & 0xff1f;
                }
            }
        }
        else
        {
                // 0xTRBL; 1=end, 0=open 
                if (((*report_flag) & 0x00f0)== 0x00f0)
                {
                    // the first time, the flag is set
                    (*report_flag) = ((*report_flag) & 0xff0f) | 0x0000;
                }
                else
                {
                    (*report_flag) = (*report_flag) & 0xff0f;
                }
        }        
    }

    // tiles on left = min x
    if (feature_root->tx==feature_min_coord.x)
    {
        if (feature_root->child_l_lk!=NULL)
        {
            if(feature_root->child_l_lk->game_feature==END_FEATURE)
            {
                // 0xTRBL; 1=end, 0=open 
                if (((*report_flag) & 0x000f)== 0x000f)
                {
                    // the first time, the flag is set
                    (*report_flag) = ((*report_flag) & 0xfff0) | 0x0001;
                }
                else
                {
                    (*report_flag) = (*report_flag) & 0xfff1;
                }
            }
        }
        else
        {
                // 0xTRBL; 1=end, 0=open 
                if (((*report_flag) & 0x000f)== 0x000f)
                {
                    // the first time, the flag is set
                    (*report_flag) = ((*report_flag) & 0xfff0) | 0x0000;
                }
                else
                {
                    (*report_flag) = (*report_flag) & 0xfff0;
                }
        }        
    }

    return;
}

void init_cartilemap_node_array(GAME_FEATURE_NODE_ptr* new_nodes_array, u16 new_node_array_sz)
{
	int iter;
	for (iter=0; iter<new_node_array_sz; iter=iter+1)
	{
		new_nodes_array[iter]=NULL;
	}
}
// cartilemap (= cartlmp) ~ carcassonne category (car cat)
// cartilemap id = car cat id = `rand_cat_id`
// cartilemap coord = car cat coord = `car_coord`
void create_cartilemap_node (u16* flag_array, u16 flag_array_size_width, u16 feature_type_idx,
							GAME_FEATURES cartilemap_id, COORD_2D cartilemap_coord,
							GAME_FEATURE_NODE_ptr* cartilemap_node_array, u16 cartilemap_node_array_sz)
{
	// reset the array
	init_cartilemap_node_array(cartilemap_node_array, cartilemap_node_array_sz);
	// compute results
	s32 iter=0, node_iter=0;
	for(iter=0; iter<flag_array_size_width; iter++)
	{
		if(flag_array[feature_type_idx*flag_array_size_width+ iter]!=0xffff)
		{
			// exists an indepedent feature
			// cartilemap node <> car tile (= graphical tile to create a cartilemap),
			// but the function `create_node` can be reused for cartilemap node,
			// as long as the GAME_FEATURES argument <> any existent defined GAME_FEATURES in `tile_vram_description`,
			// and the tid = car cat id
			if (node_iter< cartilemap_node_array_sz)
			{
				cartilemap_node_array[node_iter]=create_node(cartilemap_coord.x, cartilemap_coord.y, cartilemap_id, NA_FEATURE, NA_DIR);
				switch(flag_array[feature_type_idx*flag_array_size_width+ iter])
				{
					// 	   TRBL
					case 0x0111: // 273
						cartilemap_node_array[node_iter]->child_r_lk=&end_node;
						cartilemap_node_array[node_iter]->child_bot_lk=&end_node;
						cartilemap_node_array[node_iter]->child_l_lk=&end_node;
						break;
					case 0x1101: // 4353
						cartilemap_node_array[node_iter]->child_top_lk=&end_node;
						cartilemap_node_array[node_iter]->child_r_lk=&end_node;
						cartilemap_node_array[node_iter]->child_l_lk=&end_node;
						break;
					case 0x1110: // 4368
						cartilemap_node_array[node_iter]->child_top_lk=&end_node;
						cartilemap_node_array[node_iter]->child_r_lk=&end_node;
						cartilemap_node_array[node_iter]->child_bot_lk=&end_node;
						break;	
					case 0x1011: // 4113
						cartilemap_node_array[node_iter]->child_top_lk=&end_node;
						cartilemap_node_array[node_iter]->child_bot_lk=&end_node;
						cartilemap_node_array[node_iter]->child_l_lk=&end_node;
						break;
					case 0x0101: // 257
						cartilemap_node_array[node_iter]->child_r_lk=&end_node;
						cartilemap_node_array[node_iter]->child_l_lk=&end_node;
						break;
					case 0x1010: // 4112
						cartilemap_node_array[node_iter]->child_top_lk=&end_node;
						cartilemap_node_array[node_iter]->child_bot_lk=&end_node;
						break;
					case 0x0010: // 16
						cartilemap_node_array[node_iter]->child_bot_lk=&end_node;
						break;
					case 0x0001: // 1
						cartilemap_node_array[node_iter]->child_l_lk=&end_node;
						break;
					case 0x1000: // 4096
						cartilemap_node_array[node_iter]->child_top_lk=&end_node;
						break;
					case 0x0100: // 256
						cartilemap_node_array[node_iter]->child_r_lk=&end_node;
						break;
					case 0x0011: // 17
						cartilemap_node_array[node_iter]->child_bot_lk=&end_node;
						cartilemap_node_array[node_iter]->child_l_lk=&end_node;
						break;
					case 0x1001: // 4097
						cartilemap_node_array[node_iter]->child_top_lk=&end_node;
						cartilemap_node_array[node_iter]->child_l_lk=&end_node;
						break;
					case 0x1100: // 4352
						cartilemap_node_array[node_iter]->child_top_lk=&end_node;
						cartilemap_node_array[node_iter]->child_r_lk=&end_node;
						break;
					case 0x0110: // 272
						cartilemap_node_array[node_iter]->child_r_lk=&end_node;
						cartilemap_node_array[node_iter]->child_bot_lk=&end_node;
						break;
					default:
						// nothing
						break;
				}
				node_iter= node_iter+1;
			}
			
		}
	}
}

void feature_report_per_cartilemap_implementation (u16* feature_flag_array, u16 feature_flag_array_sz,
													unsigned short *cur_car_tile_map_asm_id)
{
	// feature_flag_array[0][feature_flag_array_sz]: cities
	// feature_flag_array[1][feature_flag_array_sz]: street
	// ....

	// === 
	// FEATURE REPORT 
	// 2. checking the available feature 
	// ===
	//			the tile position is relative within the current carcassonne tile
	//			therefore, the car_r and car_col is the coord of the tile as well
	u32 fts_array_size =9, str_fts_array_sz=9;
	GAME_FEATURE_NODE_START city_features_per_tilemap[fts_array_size],
							str_features_per_tilemap[str_fts_array_sz];
	init_features_per_tilemap(city_features_per_tilemap, fts_array_size);
	init_features_per_tilemap(str_features_per_tilemap, str_fts_array_sz);

	GAME_FEATURES tile_type;
	u32 number_new_nodes =4;
	GAME_FEATURE_NODE_ptr new_nodes[number_new_nodes];
	new_nodes[0] = NULL;
	new_nodes[1] = NULL;
	new_nodes[2] = NULL;
	new_nodes[3] = NULL;

	int iter_col, iter_r;
		// CITY + STREETS
	for (iter_r = 0; iter_r < 3; iter_r++)
	{
		for (iter_col=0; iter_col<3; iter_col++)
		{
			unsigned short  tile_vram_id = cur_car_tile_map_asm_id[iter_r*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
			tile_type = tile_vram_description[tile_vram_id];

			// ===
			// create nodes
			if (
				new_nodes[0]==NULL
				&& new_nodes[1]==NULL
				&& new_nodes[2]==NULL
				&& new_nodes[3]==NULL
			)
			{
				switch (tile_vram_id)
				{
					case 3:
						
						new_nodes[0]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 2 && iter_col==0)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							)
						{
							// check right
							unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[r_tile] != STREET)
							{
								new_nodes[0]->child_r_lk= &end_node;
							}
						}
						
						if ((iter_r == 0 && iter_col==2) 
							|| (iter_r == 1 && iter_col==2)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							)
						{
							// check left
							unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[l_tile] != STREET)
							{
								new_nodes[0]->child_l_lk= &end_node;
							}
						}
						
						break;
					case 4:
						
						new_nodes[0]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						if ((iter_r == 2 && iter_col==0) 
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							// check top
							unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[top_tile] != STREET)
							{
								new_nodes[0]->child_top_lk= &end_node;
							}
						}
						
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 0 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							// check bot
							unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[bot_tile] != STREET)
							{
								new_nodes[0]->child_bot_lk= &end_node;
							}
						}
						
						break;
					case 9: // 3 independent streets
						
						new_nodes[0]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[1]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[2]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						
						// add end nodes
						new_nodes[0]->child_top_lk=&end_node;
						new_nodes[0]->child_bot_lk=&end_node;
						new_nodes[0]->child_l_lk=&end_node;
						new_nodes[1]->child_top_lk=&end_node;
						new_nodes[1]->child_r_lk=&end_node;
						new_nodes[1]->child_l_lk=&end_node;
						new_nodes[2]->child_top_lk=&end_node;
						new_nodes[2]->child_r_lk=&end_node;
						new_nodes[2]->child_bot_lk=&end_node;
						break;
					case 10: // 3 independent streets
						
						new_nodes[0]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[1]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[2]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						
						// add end nodes
						new_nodes[0]->child_r_lk=&end_node;
						new_nodes[0]->child_bot_lk=&end_node;
						new_nodes[0]->child_l_lk=&end_node;
						new_nodes[1]->child_top_lk=&end_node;
						new_nodes[1]->child_r_lk=&end_node;
						new_nodes[1]->child_l_lk=&end_node;
						new_nodes[2]->child_top_lk=&end_node;
						new_nodes[2]->child_r_lk=&end_node;
						new_nodes[2]->child_bot_lk=&end_node;
						break;
					case 11: // 3 independent streets
						
						new_nodes[0]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[1]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[2]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						
						// add end nodes
						new_nodes[0]->child_r_lk=&end_node;
						new_nodes[0]->child_bot_lk=&end_node;
						new_nodes[0]->child_l_lk=&end_node;
						new_nodes[1]->child_top_lk=&end_node;
						new_nodes[1]->child_bot_lk=&end_node;
						new_nodes[1]->child_l_lk=&end_node;
						new_nodes[2]->child_top_lk=&end_node;
						new_nodes[2]->child_r_lk=&end_node;
						new_nodes[2]->child_bot_lk=&end_node;
						break;
					case 12: // 3 independent streets
						
						new_nodes[0]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[1]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[2]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						
						// add end nodes
						new_nodes[0]->child_r_lk=&end_node;
						new_nodes[0]->child_bot_lk=&end_node;
						new_nodes[0]->child_l_lk=&end_node;
						new_nodes[1]->child_top_lk=&end_node;
						new_nodes[1]->child_bot_lk=&end_node;
						new_nodes[1]->child_l_lk=&end_node;
						new_nodes[2]->child_top_lk=&end_node;
						new_nodes[2]->child_r_lk=&end_node;
						new_nodes[2]->child_l_lk=&end_node;	
						break;
					case 13: // 4 independent streets
						
						new_nodes[0]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[1]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[2]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[3]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						
						// add end nodes
						new_nodes[0]->child_r_lk=&end_node;
						new_nodes[0]->child_bot_lk=&end_node;
						new_nodes[0]->child_l_lk=&end_node;

						new_nodes[1]->child_top_lk=&end_node;
						new_nodes[1]->child_bot_lk=&end_node;
						new_nodes[1]->child_l_lk=&end_node;

						new_nodes[2]->child_top_lk=&end_node;
						new_nodes[2]->child_r_lk=&end_node;
						new_nodes[2]->child_l_lk=&end_node;
						
						new_nodes[3]->child_top_lk=&end_node;
						new_nodes[3]->child_r_lk=&end_node;
						new_nodes[3]->child_bot_lk=&end_node;
						break;
					case 24: // special city tile
					// GAME_FEATURE_NODE_ptr create_node (s32 tx_coord, s32 ty_coord, u32 tid, GAME_FEATURES tile_feature, DIRECTION parent_direction);
						
						new_nodes[0]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[1]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						
						// add the end nodes
						new_nodes[0]->child_r_lk = &end_node;
						new_nodes[0]->child_bot_lk = &end_node;
						new_nodes[1]->child_top_lk = &end_node;
						new_nodes[1]->child_l_lk = &end_node;
						break;
					case 25: // speicial city tile
						
						new_nodes[0]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						new_nodes[1]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						
						// add the end nodes
						new_nodes[0]->child_bot_lk = &end_node;
						new_nodes[0]->child_l_lk = &end_node;
						new_nodes[1]->child_top_lk = &end_node;
						new_nodes[1]->child_r_lk = &end_node;
						break;
					case 23: // all open, check adjacent tile to determine end point 
							// it falls through to case 14, and execute the same thing as in case 14.
					case 14: // all open, check adjacent tile to determine end point
						// reference: 
						// [1](https://alexanderobregon.substack.com/p/c-control-flow-with-if-switch-and)
						
						new_nodes[0]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						
						// checking on the top side
						if ((iter_r == 2 && iter_col==0) 
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[top_tile] != CITY)
							{
								new_nodes[0]->child_top_lk= &end_node;
							}
						}

						// checking on the right side
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 2 && iter_col==0)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							)
						{
							unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[r_tile] != CITY)
							{
								new_nodes[0]->child_r_lk= &end_node;
							}
						}

						// checking on the bot side
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 0 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[bot_tile] != CITY)
							{
								new_nodes[0]->child_bot_lk= &end_node;
							}
						}

						// checking on the left side
						if ((iter_r == 0 && iter_col==2) 
							|| (iter_r == 1 && iter_col==2)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							)
						{
							unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[l_tile] != CITY)
							{
								new_nodes[0]->child_l_lk= &end_node;
							}
						}

						break;
					default:
						
						if (tile_type == CITY || STREET)
						{
							new_nodes[0]= create_node(iter_col, iter_r, tile_vram_id, tile_type, NA_DIR);
						}

				}
			}
			
			// ===
			// insert node, merge feature, delete the merged feature except the ref feature where everything is merged into.
				// insert,
			switch(tile_type)
			{
				case CITY:
					insert_nodes_into_existent_ftrs(city_features_per_tilemap, fts_array_size,
											new_nodes, number_new_nodes);
						// merge, delete merged features
					check_all_merge_possibilities(city_features_per_tilemap, fts_array_size);
					break;
				case STREET:
					insert_nodes_into_existent_ftrs(str_features_per_tilemap, str_fts_array_sz,
											new_nodes, number_new_nodes);
						// merge, delete merged features
					check_all_merge_possibilities(str_features_per_tilemap, str_fts_array_sz);
					break;	
				default:
					// reset all new_nodes
					if (new_nodes[0]!=NULL)
					{
						free(new_nodes[0]);
						new_nodes[0]=NULL;
					}
					if (new_nodes[1]!=NULL)
					{
						free(new_nodes[1]);
						new_nodes[1]=NULL;
					}
					if (new_nodes[2]!=NULL)
					{
						free(new_nodes[2]);
						new_nodes[2]=NULL;
					}
					if (new_nodes[3]!=NULL)
					{
						free(new_nodes[3]);
						new_nodes[3]=NULL;
					}
			}
						
		}
	}
	
	
	// ==== 
	// FEATURE REPORT
	// 1. at the moment, no need to store just report -> must delete the feature.
	// ====
	// report end-open flags on the exisitng feature
			// CITY
	int fts_iter_a = 0, eoflg_iter=0;
	for (fts_iter_a=0; fts_iter_a < fts_array_size; fts_iter_a++)
	{
		MIN_OR_MAX option_max = MAX, option_min= MIN;
		COORD_2D min_res, max_res;
		if (city_features_per_tilemap[fts_iter_a].root!=NULL)
		{
			s32 encounter =0;
			// bool feature_min_max_coord (GAME_FEATURE_NODE_ptr feature_root, MIN_OR_MAX comp_info, COORD_2D* result, s32* cnt);
			feature_min_max_coord (city_features_per_tilemap[fts_iter_a].root, option_max, &max_res, &encounter);
			encounter =0;
			feature_min_max_coord (city_features_per_tilemap[fts_iter_a].root, option_min, &min_res, &encounter);
			// void feature_report_per_cartilemap (GAME_FEATURE_NODE_ptr feature_root, u16* report_flag, 
			//                  COORD_2D feature_min_coord, COORD_2D feature_max_coord)
			if (eoflg_iter<feature_flag_array_sz)
			{
				feature_report_per_cartilemap (city_features_per_tilemap[fts_iter_a].root, &feature_flag_array[0*feature_flag_array_sz + eoflg_iter], 
								min_res, max_res);
				eoflg_iter= eoflg_iter+1;
			}
			else
			{
				// out of range, for storing city feature. do nothing
			}
			
			
		}
		
	}
			// STREET
	fts_iter_a = 0, eoflg_iter=0;
	for (fts_iter_a=0; fts_iter_a < str_fts_array_sz; fts_iter_a++)
	{
		MIN_OR_MAX option_max = MAX, option_min= MIN;
		COORD_2D min_res, max_res;
		if (str_features_per_tilemap[fts_iter_a].root!=NULL)
		{
			s32 encounter =0;
			// bool feature_min_max_coord (GAME_FEATURE_NODE_ptr feature_root, MIN_OR_MAX comp_info, COORD_2D* result, s32* cnt);
			feature_min_max_coord (str_features_per_tilemap[fts_iter_a].root, option_max, &max_res, &encounter);
			encounter =0;
			feature_min_max_coord (str_features_per_tilemap[fts_iter_a].root, option_min, &min_res, &encounter);
			// void feature_report_per_cartilemap (GAME_FEATURE_NODE_ptr feature_root, u16* report_flag, 
			//                  COORD_2D feature_min_coord, COORD_2D feature_max_coord)
			if (eoflg_iter<feature_flag_array_sz)
			{
				feature_report_per_cartilemap (str_features_per_tilemap[fts_iter_a].root, &feature_flag_array[1*feature_flag_array_sz + eoflg_iter], 
								min_res, max_res);
				eoflg_iter= eoflg_iter+1;
			}
			else
			{
				// out of range, for storing city feature. do nothing
			}
			
			
		}
		
	}
	// delete/ free any feature existing in `features_per_tilemap`
		// CITY
	for (fts_iter_a=0; fts_iter_a < fts_array_size; fts_iter_a++)
	{
		if (city_features_per_tilemap[fts_iter_a].root!=NULL)
		{
			delete_whole_feature(city_features_per_tilemap[fts_iter_a].root);
		}
		
	}
		// STREET
	for (fts_iter_a=0; fts_iter_a < str_fts_array_sz; fts_iter_a++)
	{
		if (str_features_per_tilemap[fts_iter_a].root!=NULL)
		{
			
			delete_whole_feature(str_features_per_tilemap[fts_iter_a].root);
		}
		
	}
	return;	
}
void report_amount_features_per_cartilemap (u16* flag_array, u16 flag_array_size, u16* result, u16 result_sz)
{
	// result is 1D array.
	// result[0] = CITY
	// result[1] = STREET
	u16 iter, iter_r, iter_col;
	u16 flag_array_width=(flag_array_size/result_sz);
	for (iter=0; iter<result_sz; iter=iter+1)
	{
		result[iter]=0;	
	}

	for (iter_r=0; iter_r<result_sz; iter_r=iter_r+1)
	{
		for (iter_col=0; iter_col < flag_array_width; iter_col=iter_col+1)
		{
			if (flag_array[iter_r*flag_array_width + iter_col]!=0xffff)
			{
				result[iter_r]=result[iter_r]+1;
			}
		}
		
	}
	return;
}

void _report_num_game_features (GAME_FEATURE_NODE_START* game_uf_array, u16 game_uf_array_sz, 
							u32* all_cities, u32* finished_cities)
{
	// This function is used for all features
	// 1. Street (no save for finished street)
	// 2. Field (want to save the finished field)
	// 3. City (want to save the finished city)

	s32 iter=0;
	bool status=false;
	*all_cities = 0;
	// *finished_cities=0;
	for(iter=0; iter<game_uf_array_sz; iter++)
	{
		if(game_uf_array[iter].root!=NULL)
		{
			*all_cities= *all_cities+1;
			// bool feature_complete_check (GAME_FEATURE_NODE_ptr feature_root);
			status = feature_complete_check (game_uf_array[iter].root);
			if (status == true)
			{
				*finished_cities=*finished_cities+1;
				// delete the complete game cities
				// GAME_FEATURE_NODE_ptr delete_whole_feature (GAME_FEATURE_NODE_ptr feature_root);
				game_uf_array[iter].root=delete_whole_feature(game_uf_array[iter].root);
				*all_cities= *all_cities-1;
				
			}
		}
	}

}

void report_num_game_features (GAME_FEATURE_NODE_START* game_uf_array, u16 game_uf_array_sz,
							GAME_FEATURE_NODE_START* game_f_array, u16 game_f_array_sz, 
							u32* all_cities, u32* finished_cities)
{
	// This function is used for all features
	// 1. Street (no save for finished street) 
	// = (game_f_array=NULL, game_f_array_sz= 0)
	// 2. Field (want to keep the finished field in the original array) 
	// = (game_f_array=NULL, game_f_array_sz= any integer)
	// 3. City (want to save the finished city in a seperate array) 
	// = (game_f_array!=NULL, game_f_array_sz > 5)

	s32 iter=0, iter_game_f_array=0;
	bool status=false;
	*all_cities = 0;
	
	for(iter=0; iter<game_uf_array_sz; iter++)
	{
		if(game_uf_array[iter].root!=NULL)
		{
			*all_cities= *all_cities+1;
			// bool feature_complete_check (GAME_FEATURE_NODE_ptr feature_root);
			status = feature_complete_check (game_uf_array[iter].root);
			if (status == true)
			{

				if ((game_f_array_sz > 5)
					&& (game_f_array != NULL))
				{
					*finished_cities=*finished_cities+1;
					*all_cities= *all_cities-1;
					// features, which the finished feature must be saved
					// Move the complete (i.e finished) game cities into the finished feature array
					if ((*finished_cities) < (game_f_array_sz+1))
					{
						game_f_array[(*finished_cities-1)].root =  game_uf_array[iter].root;
					}
					// Remove the complete cities from the unfinished feature array
					game_uf_array[iter].root=NULL;

				}
				else if ((game_f_array_sz==0)
					&& (game_f_array == NULL))
				{
					*finished_cities=*finished_cities+1;
					*all_cities= *all_cities-1;
					// features, which the finished feature can be deleted
					// delete the complete game cities
					// GAME_FEATURE_NODE_ptr delete_whole_feature (GAME_FEATURE_NODE_ptr feature_root);
					game_uf_array[iter].root=delete_whole_feature(game_uf_array[iter].root);
				}
				else if ((game_f_array_sz < 5)
					&& (game_f_array != NULL))
				{
					*finished_cities=*finished_cities+1;
					*all_cities= *all_cities-1;
					// features, which the finished feature must be saved
					// Move the complete (i.e finished) game cities into the finished feature array
					if (iter_game_f_array < game_f_array_sz)
					{
						game_f_array[iter_game_f_array].root =  game_uf_array[iter].root;
						iter_game_f_array = iter_game_f_array +1;
					}
					// Remove the complete cities from the unfinished feature array
					game_uf_array[iter].root=NULL;
				}
				else
				{
					// no saving to another array
					// no deleting
				}
								
			}
		}
	}

}
bool feature_complete_check (GAME_FEATURE_NODE_ptr feature_root)
{
    if(feature_root==NULL)
    {
        return false;
    }

    if(feature_root->game_feature==END_FEATURE)
    {
        return true;
    }
    
    if (feature_root->parent_top_lk==NULL)
    {
        if (feature_complete_check(feature_root->child_top_lk))
        {
            // nothing
        }
        else
        {
            return false;
        }    
    }
    
    if(feature_root->parent_r_lk==NULL)
    {
        if(feature_complete_check(feature_root->child_r_lk))
        {
            // nothing
        }
        else
        {
            return false;
        }
        
    }
        
    if(feature_root->parent_bot_lk==NULL)
    {
        if(feature_complete_check(feature_root->child_bot_lk))
        {
            // nothing
        }
        else
        {
            return false;
        }
    }
            
    if(feature_root->parent_l_lk==NULL)
    {
        if(feature_complete_check(feature_root->child_l_lk))
        {
            // nothing
        }
        else
        {
            return false;
        }
    }
                
    return true;
}

bool node_exist (GAME_FEATURE_NODE_ptr feature_root, GAME_FEATURE_NODE_ptr new_node)
{
    if(feature_root==NULL || feature_root->game_feature== END_FEATURE)
    {
        return false;
    }

    if ((feature_root->tx==new_node->tx) 
        && (feature_root->ty==new_node->ty))
    {
        return true;
    }

    if (node_exist(feature_root->child_top_lk, new_node))
    {
        return true;
    }
    
    if (node_exist(feature_root->child_r_lk, new_node))
    {
        return true;
    }

    if (node_exist(feature_root->child_bot_lk, new_node))
    {
        return true;
    }

    if (node_exist(feature_root->child_l_lk, new_node))
    {
        return true;
    }

    return false;
}

bool node_exist_by_node_addr (GAME_FEATURE_NODE_ptr feature_root, GAME_FEATURE_NODE_ptr node_addr)
{
    if(feature_root==NULL || feature_root->game_feature== END_FEATURE)
    {
        return false;
    }

    if (feature_root == node_addr)
    {
        return true;
    }

    if (node_exist_by_node_addr(feature_root->child_top_lk, node_addr))
    {
        return true;
    }
    
    if (node_exist_by_node_addr(feature_root->child_r_lk, node_addr))
    {
        return true;
    }

    if (node_exist_by_node_addr(feature_root->child_bot_lk, node_addr))
    {
        return true;
    }

    if (node_exist_by_node_addr(feature_root->child_l_lk, node_addr))
    {
        return true;
    }

    return false;
}

GAME_FEATURE_NODE_ptr node_exist_return_node (GAME_FEATURE_NODE_ptr feature_root, GAME_FEATURE_NODE_ptr input_node, GAME_FEATURE_NODE_ptr *found_node)
    // return pointer to node, if node already exists in the feature; otherwise,
    // return NULL
{
    if(feature_root==NULL || feature_root->game_feature== END_FEATURE)
    {
        return NULL;
    }

    if ((feature_root->tx==input_node->tx) 
        && (feature_root->ty==input_node->ty))
    {
        *found_node = feature_root;
        return feature_root;
    }

    if (node_exist_return_node(feature_root->child_top_lk, input_node, found_node))
    {
        return feature_root->child_top_lk;
    }
    
    if (node_exist_return_node(feature_root->child_r_lk, input_node, found_node))
    {
        return feature_root->child_r_lk;
    }

    if (node_exist_return_node(feature_root->child_bot_lk, input_node, found_node))
    {
        return feature_root->child_bot_lk;
    }

    if (node_exist_return_node(feature_root->child_l_lk, input_node, found_node))
    {
        return feature_root->child_l_lk;
    }

    return NULL;
}
void _track_fields_game (GAME_FEATURE_NODE_START* field_feature_array, u16 field_feature_array_sz,
							unsigned short *cur_car_tile_map_asm_id, COORD_2D curr_tile_coord_wo_wrap)
{
	// RULE:
	// 1. CITY tile WITH FIELD, IS a FIELD tile node 
	// with OPEN DIR where FIELD is, END DIR where CITY is 
	// 1.1 CITY ONLY tile (NO FIELD), number of sides ADJ FIELDS/ STREET = newly created FIELD node,
	// with OPEN DIR where the tile ADJ FIELD/CITY WITH FIELD, END FIR where tile ADJ CITY/STREET.
	// 2. STREET type tile is NOT FIELD tile. = end condition for field structure.
	// 3. GARDEN, CHURCH are FIELD type tile as well.
	// 4. 1 cartilemap = 4 field node 
	// => Coordinate of field node.x = Cartilemap coordinate.x /2
	// && Coordinate of field node.y = Cartilemap coordinate.y /2 
	// 5. Merge rule: only field feature structure adj to the newly created nodes -> related to the merging check !
	u32 field_for_merg_chk_sz=4;
	GAME_FEATURE_NODE_START field_for_merg_chk[field_for_merg_chk_sz];
	field_for_merg_chk[0].root=NULL;
	field_for_merg_chk[1].root=NULL;
	field_for_merg_chk[2].root=NULL;
	field_for_merg_chk[3].root=NULL;
	u32 idx_field_for_merg_chk_vs_idx_field_feature_arr[field_feature_array_sz];
	s32 idx_ftr_arr_for_merg_chk[field_for_merg_chk_sz];


	GAME_FEATURES tile_type;
	u32 number_new_nodes =4;
	GAME_FEATURE_NODE_ptr new_nodes[number_new_nodes];
	new_nodes[0] = NULL;
	new_nodes[1] = NULL;
	new_nodes[2] = NULL;
	new_nodes[3] = NULL;

	int iter_col, iter_r, node_idx=0;

	for (iter_r = 0; iter_r < 3; iter_r++)
	{
		for (iter_col=0; iter_col<3; iter_col++)
		{
			unsigned short  tile_vram_id = cur_car_tile_map_asm_id[iter_r*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
			tile_type = tile_vram_description[tile_vram_id];
			COORD_2D car_coord;
			map_tile_to_ctile(curr_tile_coord_wo_wrap.x, curr_tile_coord_wo_wrap.y, &car_coord.x, &car_coord.y);
			COORD_2D node_coord;
			if (iter_r==0 && iter_col==0) // tl tile
			{
				node_coord.x=car_coord.x*2;
				node_coord.y=car_coord.y*2;
			}
			else if (iter_r==0 && iter_col==2) // tr tile
			{
				node_coord.x=car_coord.x*2+1;
				node_coord.y=car_coord.y*2;
			}
			else if (iter_r==2 && iter_col==0) // bl tile
			{
				node_coord.x=car_coord.x*2;
				node_coord.y=car_coord.y*2+1;
			}
			else if (iter_r==2 && iter_col==2) // br tile
			{
				node_coord.x=car_coord.x*2+1;
				node_coord.y=car_coord.y*2+1;
			}
			
				// middle tile of cartilemap for checking later
			unsigned short mid_tile = cur_car_tile_map_asm_id[1*3 + 1]+CAR_TILE_OFFSET_IN_VRAM;

			// ===
			// create nodes
			
			// only create/check node only at the corner
			if ((iter_r==0 && iter_col==0)
				|| (iter_r==0 && iter_col==2)
				|| (iter_r==2 && iter_col==0)
				|| (iter_r==2 && iter_col==2))
			{
				if (node_idx<number_new_nodes-1
					&& new_nodes[node_idx]!=NULL)
				{
					node_idx=node_idx+1;	
				}

				switch (tile_vram_id)
				{
					case 26: // GARDEN == FIELD
					case 27: // CHURCH == FIELD
					case 2: // FIELD, the only field type tile.
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						
						// checking on the top side
						if ((iter_r == 2 && iter_col==0) 
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (!valid_adj_for_field_node(top_tile))
							{
								new_nodes[node_idx]->child_top_lk= &end_node;
							}
						}

						// checking on the right side
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 2 && iter_col==0)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							)
						{
							unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
							if (!valid_adj_for_field_node(r_tile))
							{
								new_nodes[node_idx]->child_r_lk= &end_node;
							}
						}

						// checking on the bot side
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 0 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (!valid_adj_for_field_node(bot_tile))
							{
								new_nodes[node_idx]->child_bot_lk= &end_node;
							}
						}

						// checking on the left side
						if ((iter_r == 0 && iter_col==2) 
							|| (iter_r == 1 && iter_col==2)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							)
						{
							unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
							if (!valid_adj_for_field_node(l_tile))
							{
								new_nodes[node_idx]->child_l_lk= &end_node;
							}
						}
						break;
					case 23: // ONLY CITY (all open)
					case 14: // ONLY CITY (all open)
						// checking the middle tile of the cartilemap
						// unsigned short mid_tile = cur_car_tile_map_asm_id[1*3 + 1]+CAR_TILE_OFFSET_IN_VRAM;
						if (tile_vram_description[mid_tile]!=CITY)
						{
							// According to carcassonne tile map rule,
							// 1. the position of this tile should either be @
							// cartilemap corners or
							// cartile map edge middle.
							// 2. this city tile is ~ field node/tile
							new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
							new_nodes[node_idx]->child_top_lk=&end_node;
							new_nodes[node_idx]->child_r_lk=&end_node;
							new_nodes[node_idx]->child_bot_lk=&end_node;
							new_nodes[node_idx]->child_l_lk=&end_node;

							// check open/end dir condition 
							unsigned short same_row_right_tile = cur_car_tile_map_asm_id[iter_r*3 + 2]+CAR_TILE_OFFSET_IN_VRAM;
							unsigned short same_row_left_tile = cur_car_tile_map_asm_id[iter_r*3 + 0]+CAR_TILE_OFFSET_IN_VRAM;
							unsigned short same_col_top_tile = cur_car_tile_map_asm_id[0*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							unsigned short same_col_bot_tile = cur_car_tile_map_asm_id[2*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
								// tile position @ cartilemap corner
							if (iter_r==0 && iter_col==0)
							{
								// tl corner
								if (is_city_and_field_tile(same_row_right_tile))
								{
									new_nodes[node_idx]->child_r_lk=NULL;
								}
								if (is_city_and_field_tile(same_col_bot_tile))
								{
									new_nodes[node_idx]->child_bot_lk=NULL;
								}
							}
							if (iter_r==0 && iter_col==2)
							{
								// tr corner
								if (is_city_and_field_tile(same_row_left_tile))
								{
									new_nodes[node_idx]->child_l_lk=NULL;
								}
								if (is_city_and_field_tile(same_col_bot_tile))
								{
									new_nodes[node_idx]->child_bot_lk=NULL;
								}
							}
							if (iter_r==2 && iter_col==2)
							{
								// br corner
								if (is_city_and_field_tile(same_row_left_tile))
								{
									new_nodes[node_idx]->child_l_lk=NULL;
								}
								if (is_city_and_field_tile(same_col_top_tile))
								{
									new_nodes[node_idx]->child_top_lk=NULL;
								}
							}
							if (iter_r==2 && iter_col==0)
							{
								// bl corner
								if (is_city_and_field_tile(same_row_right_tile))
								{
									new_nodes[node_idx]->child_r_lk=NULL;
								}
								if (is_city_and_field_tile(same_col_top_tile))
								{
									new_nodes[node_idx]->child_top_lk=NULL;
								}
							}
							if((iter_r==0 && iter_col==1)
								|| (iter_r==2 && iter_col==1)
								)
							{
								// middle t/b edge
								if (is_city_and_field_tile(same_row_right_tile)
									|| is_city_and_field_tile(same_row_left_tile)
									)
								{
									new_nodes[node_idx]->child_r_lk=NULL;
									new_nodes[node_idx]->child_l_lk=NULL;
								}
							}
							if((iter_r==1 && iter_col==0)
								|| (iter_r==1 && iter_col==2)
								)
							{
								// middle l/r edge
								if (is_city_and_field_tile(same_col_top_tile)
									|| is_city_and_field_tile(same_col_bot_tile)
									)
								{
									new_nodes[node_idx]->child_top_lk=NULL;
									new_nodes[node_idx]->child_bot_lk=NULL;
								}
							}	
						}
						break;
					case 15: // city+filed, field open r&bot
							// According to carcassonne graphic tile rule,
							// this type of tile ONLY @ cartilemap corners
					case 19:
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						new_nodes[node_idx]->child_top_lk=&end_node;
						new_nodes[node_idx]->child_l_lk=&end_node;
						// check adj tile along the field open dir
							// right dir
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 2 && iter_col==0)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							)
						{
							unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[r_tile]==STREET)
							{
								new_nodes[node_idx]->child_r_lk= &end_node;
							}
						}
							// the bot dir
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 0 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[bot_tile]==STREET)
							{
								new_nodes[node_idx]->child_bot_lk= &end_node;
							}
						}

						// check the middle tile of cartilemap,
						// if the middle is street/field/garden/church,
						// one/both of the city side of this tile will be open for field connection
						if ( 
							tile_vram_description[mid_tile]== STREET
							|| tile_vram_description[mid_tile]== GARDEN
							|| tile_vram_description[mid_tile]== CHURCH
							|| tile_vram_description[mid_tile]== FIELD
							)
						{
							// city side @ t/l side
							if (iter_r==0 && iter_col==0)
							{
								// position tl corner
								// all city side must stay as `end_node`
							}
							if (iter_r==0 && iter_col==2)
							{
								// position tr corner
								new_nodes[node_idx]->child_l_lk=NULL;
							}
							if (iter_r==2 && iter_col==0)
							{
								// pos bl corner
								new_nodes[node_idx]->child_top_lk=NULL;
							}
							if (iter_r==2 && iter_col==2)
							{
								// pos br
								// ? This not happends according to carcassonne graphic tile rule
								new_nodes[node_idx]->child_top_lk=NULL;
								new_nodes[node_idx]->child_l_lk=NULL;
							}
						}
						break;
					case 16: // city+filed, field open bot&l
							// According to carcassonne graphic tile rule,
							// this type of tile ONLY @ cartilemap corners
					case 20:
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						new_nodes[node_idx]->child_top_lk=&end_node;
						new_nodes[node_idx]->child_r_lk=&end_node;
						// check adj tile along the field open dir
							// checking on the left side
						if ((iter_r == 0 && iter_col==2) 
							|| (iter_r == 1 && iter_col==2)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							)
						{
							unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[l_tile]==STREET)
							{
								new_nodes[node_idx]->child_l_lk= &end_node;
							}
						}
							// the bot dir
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 0 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[bot_tile]==STREET)
							{
								new_nodes[node_idx]->child_bot_lk= &end_node;
							}
						}

						// check the middle tile of cartilemap,
						// if the middle is street/field/garden/church,
						// one/both of the city side of this tile will be open for field connection
						if (tile_vram_description[mid_tile]== STREET
							|| tile_vram_description[mid_tile]== GARDEN
							|| tile_vram_description[mid_tile]== CHURCH
							|| tile_vram_description[mid_tile]== FIELD
							)
						{
							// city side @ t/r side
							if (iter_r==0 && iter_col==0)
							{
								// position tl corner
								new_nodes[node_idx]->child_r_lk=NULL;
							}
							if (iter_r==0 && iter_col==2)
							{
								// position tr corner
								// nothing
							}
							if (iter_r==2 && iter_col==0)
							{
								// pos bl corner
								// ? This not happends according to carcassonne graphic tile rule
								new_nodes[node_idx]->child_top_lk=NULL;
								new_nodes[node_idx]->child_r_lk=NULL;
							}
							if (iter_r==2 && iter_col==2)
							{
								// pos br
								new_nodes[node_idx]->child_top_lk=NULL;
							}
						}
						break;
					case 17: // city+filed, field open t&l
							// According to carcassonne graphic tile rule,
							// this type of tile ONLY @ cartilemap corners
					case 21:
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						new_nodes[node_idx]->child_r_lk=&end_node;
						new_nodes[node_idx]->child_bot_lk=&end_node;
						// check adj tile along the field open dir
							// checking on the left side
						if ((iter_r == 0 && iter_col==2) 
							|| (iter_r == 1 && iter_col==2)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							)
						{
							unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[l_tile]==STREET)
							{
								new_nodes[node_idx]->child_l_lk= &end_node;
							}
						}
						// checking on the top side
						if ((iter_r == 2 && iter_col==0) 
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[top_tile]==STREET)
							{
								new_nodes[node_idx]->child_top_lk= &end_node;
							}
						}

						// check the middle tile of cartilemap,
						// if the middle is street/field/garden/church,
						// one/both of the city side of this tile will be open for field connection
						if (tile_vram_description[mid_tile]== STREET
							|| tile_vram_description[mid_tile]== GARDEN
							|| tile_vram_description[mid_tile]== CHURCH
							|| tile_vram_description[mid_tile]== FIELD
							)
						{
							// city side @ r&b side
							if (iter_r==0 && iter_col==0)
							{
								// position tl corner
								// ? This not happends according to carcassonne graphic tile rule
								new_nodes[node_idx]->child_r_lk=NULL;
								new_nodes[node_idx]->child_bot_lk=NULL;
							}
							if (iter_r==0 && iter_col==2)
							{
								// position tr corner
								new_nodes[node_idx]->child_bot_lk=NULL;
							}
							if (iter_r==2 && iter_col==0)
							{
								// pos bl corner
								new_nodes[node_idx]->child_r_lk=NULL;
							}
							if (iter_r==2 && iter_col==2)
							{
								// pos br
								// nothing
							}
						}
						break;
					case 18: // city+filed, field open t&r
							// According to carcassonne graphic tile rule,
							// this type of tile ONLY @ cartilemap corners
					case 22:
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						new_nodes[node_idx]->child_l_lk=&end_node;
						new_nodes[node_idx]->child_bot_lk=&end_node;
						// check adj tile along the field open dir
							// right dir
						if ((iter_r == 0 && iter_col==0) 
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 2 && iter_col==0)
							|| (iter_r == 0 && iter_col==1)
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 1 && iter_col==1)
							)
						{
							unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[r_tile]==STREET)
							{
								new_nodes[node_idx]->child_r_lk= &end_node;
							}
						}
						// checking on the top side
						if ((iter_r == 2 && iter_col==0) 
							|| (iter_r == 2 && iter_col==1)
							|| (iter_r == 2 && iter_col==2)
							|| (iter_r == 1 && iter_col==0)
							|| (iter_r == 1 && iter_col==1)
							|| (iter_r == 1 && iter_col==2)
							)
						{
							unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
							if (tile_vram_description[top_tile]==STREET)
							{
								new_nodes[node_idx]->child_top_lk= &end_node;
							}
						}

						// check the middle tile of cartilemap,
						// if the middle is street/field/garden/church,
						// one/both of the city side of this tile will be open for field connection
						if (tile_vram_description[mid_tile]== STREET
							|| tile_vram_description[mid_tile]== GARDEN
							|| tile_vram_description[mid_tile]== CHURCH
							|| tile_vram_description[mid_tile]== FIELD
							)
						{
							// city side @ b&l side
							if (iter_r==0 && iter_col==0)
							{
								// position tl corner
								new_nodes[node_idx]->child_bot_lk=NULL;
							}
							if (iter_r==0 && iter_col==2)
							{
								// position tr corner
								// ? This not happends according to carcassonne graphic tile rule
								new_nodes[node_idx]->child_bot_lk=NULL;
								new_nodes[node_idx]->child_l_lk=NULL;
							}
							if (iter_r==2 && iter_col==0)
							{
								// pos bl corner
								// nothing	
							}
							if (iter_r==2 && iter_col==2)
							{
								// pos br
								new_nodes[node_idx]->child_l_lk=NULL;
							}
						}
						break;
					case 24: // a strand of field in the middle
							// this tile always @ cartilemap corner positions.
					case 25:
						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						new_nodes[node_idx]->child_top_lk=&end_node;
						new_nodes[node_idx]->child_r_lk=&end_node;
						new_nodes[node_idx]->child_bot_lk=&end_node;
						new_nodes[node_idx]->child_l_lk=&end_node;
						
						// Base on the position, the city side will be opened 
						// to connect to the field
						if (iter_r==0 && iter_col==0)
						{
							// position tl corner
							// ? according to carcassonne graphic tile rule: 
							//  only happens for case 25
							new_nodes[node_idx]->child_bot_lk=NULL;
							new_nodes[node_idx]->child_r_lk=NULL;
						}
						if (iter_r==0 && iter_col==2)
						{
							// position tr corner
							// ? according to carcassonne graphic tile rule: 
							//  only happens for case 24
							new_nodes[node_idx]->child_bot_lk=NULL;
							new_nodes[node_idx]->child_l_lk=NULL;
						}
						if (iter_r==2 && iter_col==0)
						{
							// pos bl corner
							// ? according to carcassonne graphic tile rule: 
							//  only happens for case 24
							new_nodes[node_idx]->child_top_lk=NULL;
							new_nodes[node_idx]->child_r_lk=NULL;
						}
						if (iter_r==2 && iter_col==2)
						{
							// pos br
							// ? according to carcassonne graphic tile rule: 
							//  only happens for case 25
							new_nodes[node_idx]->child_top_lk=NULL;
							new_nodes[node_idx]->child_l_lk=NULL;
						}
						break;
					default:
						// do nothing = no new node is created

				}
			}			
		}
	}
	// insert node, merge feature, delete the merged feature except the ref feature where everything is merged into.
		// insert,
	GAME_FEATURE_NODE_ptr copied_nodes[number_new_nodes];
	for (iter_r=0; iter_r<number_new_nodes; iter_r++)
	{
		copied_nodes[iter_r]= new_nodes[iter_r];
	}
		// after node inserted, it is deleted to NULL
	insert_nodes_into_existent_ftrs(field_feature_array, field_feature_array_sz,
							new_nodes, number_new_nodes);

	u32 iter_new_node=0, iter_ftr_arr=0, iter_meg_chk_arr=0;
		// init the flag arr
	for (iter_ftr_arr=0; iter_ftr_arr<field_feature_array_sz; iter_ftr_arr++)
	{
		idx_field_for_merg_chk_vs_idx_field_feature_arr[iter_ftr_arr]=0;
	}

	for (iter_ftr_arr=0; iter_ftr_arr<field_feature_array_sz; iter_ftr_arr++)
	{
		for (iter_new_node=0; iter_new_node<number_new_nodes; iter_new_node++)
		{
			DIRECTION find_dir;
			if(find_node(field_feature_array[iter_ftr_arr].root, copied_nodes[iter_new_node], &find_dir)!=NULL
				|| node_exist(field_feature_array[iter_ftr_arr].root, copied_nodes[iter_new_node]))
			{
				// field_for_merg_chk[iter_meg_chk_arr].root= field_feature_array[iter_ftr_arr].root;
				idx_field_for_merg_chk_vs_idx_field_feature_arr[iter_ftr_arr]=1;
			}
		}
		
	}
		//merge, delete merged features
	check_all_merge_possibilities_for_fields(field_feature_array, field_feature_array_sz, idx_field_for_merg_chk_vs_idx_field_feature_arr);

}
void track_fields_game (GAME_FEATURE_NODE_START* field_feature_array, u16 field_feature_array_sz,
							unsigned short *cur_car_tile_map_asm_id, COORD_2D curr_tile_coord_wo_wrap)
{
	// RULE:
	// 1. CITY tile WITH FIELD, IS a FIELD tile node 
	// with OPEN DIR where FIELD is, END DIR where CITY is 
	// 1.1 CITY ONLY tile (NO FIELD), number of sides ADJ FIELDS/ STREET = newly created FIELD node,
	// with OPEN DIR where the tile ADJ FIELD/CITY WITH FIELD, END FIR where tile ADJ CITY/STREET.
	// 2. STREET type tile is NOT FIELD tile. = end condition for field structure.
	// 3. GARDEN, CHURCH are FIELD type tile as well.
	// 4. 1 cartilemap = 4 field node 
	// => Coordinate of field node.x = Cartilemap coordinate.x /2
	// && Coordinate of field node.y = Cartilemap coordinate.y /2 
	// 5. Merge rule: only field feature structure adj to the newly created nodes -> related to the merging check !
	u32 field_for_merg_chk_sz=4;
	GAME_FEATURE_NODE_START field_for_merg_chk[field_for_merg_chk_sz];
	field_for_merg_chk[0].root=NULL;
	field_for_merg_chk[1].root=NULL;
	field_for_merg_chk[2].root=NULL;
	field_for_merg_chk[3].root=NULL;
	u32 idx_field_for_merg_chk_vs_idx_field_feature_arr[field_feature_array_sz];
	
	u32 number_new_nodes =4;
	GAME_FEATURE_NODE_ptr new_nodes[number_new_nodes];
	new_nodes[0] = NULL;
	new_nodes[1] = NULL;
	new_nodes[2] = NULL;
	new_nodes[3] = NULL;

	create_field_nodes(cur_car_tile_map_asm_id, curr_tile_coord_wo_wrap,
						new_nodes, number_new_nodes);

	int iter_col, iter_r;

	// for (iter_r = 0; iter_r < 3; iter_r++)
	// {
	// 	for (iter_col=0; iter_col<3; iter_col++)
	// 	{
	// 		unsigned short  tile_vram_id = cur_car_tile_map_asm_id[iter_r*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
	// 		COORD_2D car_coord;
	// 		map_tile_to_ctile(curr_tile_coord_wo_wrap.x, curr_tile_coord_wo_wrap.y, &car_coord.x, &car_coord.y);
	// 		COORD_2D node_coord;
	// 		if (iter_r==0 && iter_col==0) // tl tile
	// 		{
	// 			node_coord.x=car_coord.x*2;
	// 			node_coord.y=car_coord.y*2;
	// 		}
	// 		else if (iter_r==0 && iter_col==2) // tr tile
	// 		{
	// 			node_coord.x=car_coord.x*2+1;
	// 			node_coord.y=car_coord.y*2;
	// 		}
	// 		else if (iter_r==2 && iter_col==0) // bl tile
	// 		{
	// 			node_coord.x=car_coord.x*2;
	// 			node_coord.y=car_coord.y*2+1;
	// 		}
	// 		else if (iter_r==2 && iter_col==2) // br tile
	// 		{
	// 			node_coord.x=car_coord.x*2+1;
	// 			node_coord.y=car_coord.y*2+1;
	// 		}
			
	// 			// middle tile of cartilemap for checking later
	// 		unsigned short mid_tile = cur_car_tile_map_asm_id[1*3 + 1]+CAR_TILE_OFFSET_IN_VRAM;

	// 		// ===
	// 		// create nodes
			
	// 		// only create/check node only at the corner
	// 		if ((iter_r==0 && iter_col==0)
	// 			|| (iter_r==0 && iter_col==2)
	// 			|| (iter_r==2 && iter_col==0)
	// 			|| (iter_r==2 && iter_col==2))
	// 		{
	// 			if (node_idx<number_new_nodes-1
	// 				&& new_nodes[node_idx]!=NULL)
	// 			{
	// 				node_idx=node_idx+1;	
	// 			}

	// 			switch (tile_vram_id)
	// 			{
	// 				case 26: // GARDEN == FIELD
	// 				case 27: // CHURCH == FIELD
	// 				case 2: // FIELD, the only field type tile.
	// 					new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						
	// 					// checking on the top side
	// 					if ((iter_r == 2 && iter_col==0) 
	// 						|| (iter_r == 2 && iter_col==1)
	// 						|| (iter_r == 2 && iter_col==2)
	// 						|| (iter_r == 1 && iter_col==0)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==2)
	// 						)
	// 					{
	// 						unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (!valid_adj_for_field_node(top_tile))
	// 						{
	// 							new_nodes[node_idx]->child_top_lk= &end_node;
	// 						}
	// 					}

	// 					// checking on the right side
	// 					if ((iter_r == 0 && iter_col==0) 
	// 						|| (iter_r == 1 && iter_col==0)
	// 						|| (iter_r == 2 && iter_col==0)
	// 						|| (iter_r == 0 && iter_col==1)
	// 						|| (iter_r == 2 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						)
	// 					{
	// 						unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (!valid_adj_for_field_node(r_tile))
	// 						{
	// 							new_nodes[node_idx]->child_r_lk= &end_node;
	// 						}
	// 					}

	// 					// checking on the bot side
	// 					if ((iter_r == 0 && iter_col==0) 
	// 						|| (iter_r == 0 && iter_col==1)
	// 						|| (iter_r == 0 && iter_col==2)
	// 						|| (iter_r == 1 && iter_col==0)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==2)
	// 						)
	// 					{
	// 						unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (!valid_adj_for_field_node(bot_tile))
	// 						{
	// 							new_nodes[node_idx]->child_bot_lk= &end_node;
	// 						}
	// 					}

	// 					// checking on the left side
	// 					if ((iter_r == 0 && iter_col==2) 
	// 						|| (iter_r == 1 && iter_col==2)
	// 						|| (iter_r == 2 && iter_col==2)
	// 						|| (iter_r == 0 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						|| (iter_r == 2 && iter_col==1)
	// 						)
	// 					{
	// 						unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (!valid_adj_for_field_node(l_tile))
	// 						{
	// 							new_nodes[node_idx]->child_l_lk= &end_node;
	// 						}
	// 					}
	// 					break;
	// 				case 23: // ONLY CITY (all open)
	// 				case 14: // ONLY CITY (all open)
	// 					// checking the middle tile of the cartilemap
	// 					// unsigned short mid_tile = cur_car_tile_map_asm_id[1*3 + 1]+CAR_TILE_OFFSET_IN_VRAM;
	// 					if (tile_vram_description[mid_tile]!=CITY)
	// 					{
	// 						// According to carcassonne tile map rule,
	// 						// 1. the position of this tile should either be @
	// 						// cartilemap corners or
	// 						// cartile map edge middle.
	// 						// 2. this city tile is ~ field node/tile
	// 						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
	// 						new_nodes[node_idx]->child_top_lk=&end_node;
	// 						new_nodes[node_idx]->child_r_lk=&end_node;
	// 						new_nodes[node_idx]->child_bot_lk=&end_node;
	// 						new_nodes[node_idx]->child_l_lk=&end_node;

	// 						// check open/end dir condition 
	// 						unsigned short same_row_right_tile = cur_car_tile_map_asm_id[iter_r*3 + 2]+CAR_TILE_OFFSET_IN_VRAM;
	// 						unsigned short same_row_left_tile = cur_car_tile_map_asm_id[iter_r*3 + 0]+CAR_TILE_OFFSET_IN_VRAM;
	// 						unsigned short same_col_top_tile = cur_car_tile_map_asm_id[0*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
	// 						unsigned short same_col_bot_tile = cur_car_tile_map_asm_id[2*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
	// 							// tile position @ cartilemap corner
	// 						if (iter_r==0 && iter_col==0)
	// 						{
	// 							// tl corner
	// 							if (is_city_and_field_tile(same_row_right_tile))
	// 							{
	// 								new_nodes[node_idx]->child_r_lk=NULL;
	// 							}
	// 							if (is_city_and_field_tile(same_col_bot_tile))
	// 							{
	// 								new_nodes[node_idx]->child_bot_lk=NULL;
	// 							}
	// 						}
	// 						if (iter_r==0 && iter_col==2)
	// 						{
	// 							// tr corner
	// 							if (is_city_and_field_tile(same_row_left_tile))
	// 							{
	// 								new_nodes[node_idx]->child_l_lk=NULL;
	// 							}
	// 							if (is_city_and_field_tile(same_col_bot_tile))
	// 							{
	// 								new_nodes[node_idx]->child_bot_lk=NULL;
	// 							}
	// 						}
	// 						if (iter_r==2 && iter_col==2)
	// 						{
	// 							// br corner
	// 							if (is_city_and_field_tile(same_row_left_tile))
	// 							{
	// 								new_nodes[node_idx]->child_l_lk=NULL;
	// 							}
	// 							if (is_city_and_field_tile(same_col_top_tile))
	// 							{
	// 								new_nodes[node_idx]->child_top_lk=NULL;
	// 							}
	// 						}
	// 						if (iter_r==2 && iter_col==0)
	// 						{
	// 							// bl corner
	// 							if (is_city_and_field_tile(same_row_right_tile))
	// 							{
	// 								new_nodes[node_idx]->child_r_lk=NULL;
	// 							}
	// 							if (is_city_and_field_tile(same_col_top_tile))
	// 							{
	// 								new_nodes[node_idx]->child_top_lk=NULL;
	// 							}
	// 						}
	// 						if((iter_r==0 && iter_col==1)
	// 							|| (iter_r==2 && iter_col==1)
	// 							)
	// 						{
	// 							// middle t/b edge
	// 							if (is_city_and_field_tile(same_row_right_tile)
	// 								|| is_city_and_field_tile(same_row_left_tile)
	// 								)
	// 							{
	// 								new_nodes[node_idx]->child_r_lk=NULL;
	// 								new_nodes[node_idx]->child_l_lk=NULL;
	// 							}
	// 						}
	// 						if((iter_r==1 && iter_col==0)
	// 							|| (iter_r==1 && iter_col==2)
	// 							)
	// 						{
	// 							// middle l/r edge
	// 							if (is_city_and_field_tile(same_col_top_tile)
	// 								|| is_city_and_field_tile(same_col_bot_tile)
	// 								)
	// 							{
	// 								new_nodes[node_idx]->child_top_lk=NULL;
	// 								new_nodes[node_idx]->child_bot_lk=NULL;
	// 							}
	// 						}	
	// 					}
	// 					break;
	// 				case 15: // city+filed, field open r&bot
	// 						// According to carcassonne graphic tile rule,
	// 						// this type of tile ONLY @ cartilemap corners
	// 				case 19:
	// 					new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
	// 					new_nodes[node_idx]->child_top_lk=&end_node;
	// 					new_nodes[node_idx]->child_l_lk=&end_node;
	// 					// check adj tile along the field open dir
	// 						// right dir
	// 					if ((iter_r == 0 && iter_col==0) 
	// 						|| (iter_r == 1 && iter_col==0)
	// 						|| (iter_r == 2 && iter_col==0)
	// 						|| (iter_r == 0 && iter_col==1)
	// 						|| (iter_r == 2 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						)
	// 					{
	// 						unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (tile_vram_description[r_tile]==STREET)
	// 						{
	// 							new_nodes[node_idx]->child_r_lk= &end_node;
	// 						}
	// 					}
	// 						// the bot dir
	// 					if ((iter_r == 0 && iter_col==0) 
	// 						|| (iter_r == 0 && iter_col==1)
	// 						|| (iter_r == 0 && iter_col==2)
	// 						|| (iter_r == 1 && iter_col==0)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==2)
	// 						)
	// 					{
	// 						unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (tile_vram_description[bot_tile]==STREET)
	// 						{
	// 							new_nodes[node_idx]->child_bot_lk= &end_node;
	// 						}
	// 					}

	// 					// check the middle tile of cartilemap,
	// 					// if the middle is street/field/garden/church,
	// 					// one/both of the city side of this tile will be open for field connection
	// 					if ( 
	// 						tile_vram_description[mid_tile]== STREET
	// 						|| tile_vram_description[mid_tile]== GARDEN
	// 						|| tile_vram_description[mid_tile]== CHURCH
	// 						|| tile_vram_description[mid_tile]== FIELD
	// 						)
	// 					{
	// 						// city side @ t/l side
	// 						if (iter_r==0 && iter_col==0)
	// 						{
	// 							// position tl corner
	// 							// all city side must stay as `end_node`
	// 						}
	// 						if (iter_r==0 && iter_col==2)
	// 						{
	// 							// position tr corner
	// 							new_nodes[node_idx]->child_l_lk=NULL;
	// 						}
	// 						if (iter_r==2 && iter_col==0)
	// 						{
	// 							// pos bl corner
	// 							new_nodes[node_idx]->child_top_lk=NULL;
	// 						}
	// 						if (iter_r==2 && iter_col==2)
	// 						{
	// 							// pos br
	// 							// ? This not happends according to carcassonne graphic tile rule
	// 							new_nodes[node_idx]->child_top_lk=NULL;
	// 							new_nodes[node_idx]->child_l_lk=NULL;
	// 						}
	// 					}
	// 					break;
	// 				case 16: // city+filed, field open bot&l
	// 						// According to carcassonne graphic tile rule,
	// 						// this type of tile ONLY @ cartilemap corners
	// 				case 20:
	// 					new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
	// 					new_nodes[node_idx]->child_top_lk=&end_node;
	// 					new_nodes[node_idx]->child_r_lk=&end_node;
	// 					// check adj tile along the field open dir
	// 						// checking on the left side
	// 					if ((iter_r == 0 && iter_col==2) 
	// 						|| (iter_r == 1 && iter_col==2)
	// 						|| (iter_r == 2 && iter_col==2)
	// 						|| (iter_r == 0 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						|| (iter_r == 2 && iter_col==1)
	// 						)
	// 					{
	// 						unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (tile_vram_description[l_tile]==STREET)
	// 						{
	// 							new_nodes[node_idx]->child_l_lk= &end_node;
	// 						}
	// 					}
	// 						// the bot dir
	// 					if ((iter_r == 0 && iter_col==0) 
	// 						|| (iter_r == 0 && iter_col==1)
	// 						|| (iter_r == 0 && iter_col==2)
	// 						|| (iter_r == 1 && iter_col==0)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==2)
	// 						)
	// 					{
	// 						unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (tile_vram_description[bot_tile]==STREET)
	// 						{
	// 							new_nodes[node_idx]->child_bot_lk= &end_node;
	// 						}
	// 					}

	// 					// check the middle tile of cartilemap,
	// 					// if the middle is street/field/garden/church,
	// 					// one/both of the city side of this tile will be open for field connection
	// 					if (tile_vram_description[mid_tile]== STREET
	// 						|| tile_vram_description[mid_tile]== GARDEN
	// 						|| tile_vram_description[mid_tile]== CHURCH
	// 						|| tile_vram_description[mid_tile]== FIELD
	// 						)
	// 					{
	// 						// city side @ t/r side
	// 						if (iter_r==0 && iter_col==0)
	// 						{
	// 							// position tl corner
	// 							new_nodes[node_idx]->child_r_lk=NULL;
	// 						}
	// 						if (iter_r==0 && iter_col==2)
	// 						{
	// 							// position tr corner
	// 							// nothing
	// 						}
	// 						if (iter_r==2 && iter_col==0)
	// 						{
	// 							// pos bl corner
	// 							// ? This not happends according to carcassonne graphic tile rule
	// 							new_nodes[node_idx]->child_top_lk=NULL;
	// 							new_nodes[node_idx]->child_r_lk=NULL;
	// 						}
	// 						if (iter_r==2 && iter_col==2)
	// 						{
	// 							// pos br
	// 							new_nodes[node_idx]->child_top_lk=NULL;
	// 						}
	// 					}
	// 					break;
	// 				case 17: // city+filed, field open t&l
	// 						// According to carcassonne graphic tile rule,
	// 						// this type of tile ONLY @ cartilemap corners
	// 				case 21:
	// 					new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
	// 					new_nodes[node_idx]->child_r_lk=&end_node;
	// 					new_nodes[node_idx]->child_bot_lk=&end_node;
	// 					// check adj tile along the field open dir
	// 						// checking on the left side
	// 					if ((iter_r == 0 && iter_col==2) 
	// 						|| (iter_r == 1 && iter_col==2)
	// 						|| (iter_r == 2 && iter_col==2)
	// 						|| (iter_r == 0 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						|| (iter_r == 2 && iter_col==1)
	// 						)
	// 					{
	// 						unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (tile_vram_description[l_tile]==STREET)
	// 						{
	// 							new_nodes[node_idx]->child_l_lk= &end_node;
	// 						}
	// 					}
	// 					// checking on the top side
	// 					if ((iter_r == 2 && iter_col==0) 
	// 						|| (iter_r == 2 && iter_col==1)
	// 						|| (iter_r == 2 && iter_col==2)
	// 						|| (iter_r == 1 && iter_col==0)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==2)
	// 						)
	// 					{
	// 						unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (tile_vram_description[top_tile]==STREET)
	// 						{
	// 							new_nodes[node_idx]->child_top_lk= &end_node;
	// 						}
	// 					}

	// 					// check the middle tile of cartilemap,
	// 					// if the middle is street/field/garden/church,
	// 					// one/both of the city side of this tile will be open for field connection
	// 					if (tile_vram_description[mid_tile]== STREET
	// 						|| tile_vram_description[mid_tile]== GARDEN
	// 						|| tile_vram_description[mid_tile]== CHURCH
	// 						|| tile_vram_description[mid_tile]== FIELD
	// 						)
	// 					{
	// 						// city side @ r&b side
	// 						if (iter_r==0 && iter_col==0)
	// 						{
	// 							// position tl corner
	// 							// ? This not happends according to carcassonne graphic tile rule
	// 							new_nodes[node_idx]->child_r_lk=NULL;
	// 							new_nodes[node_idx]->child_bot_lk=NULL;
	// 						}
	// 						if (iter_r==0 && iter_col==2)
	// 						{
	// 							// position tr corner
	// 							new_nodes[node_idx]->child_bot_lk=NULL;
	// 						}
	// 						if (iter_r==2 && iter_col==0)
	// 						{
	// 							// pos bl corner
	// 							new_nodes[node_idx]->child_r_lk=NULL;
	// 						}
	// 						if (iter_r==2 && iter_col==2)
	// 						{
	// 							// pos br
	// 							// nothing
	// 						}
	// 					}
	// 					break;
	// 				case 18: // city+filed, field open t&r
	// 						// According to carcassonne graphic tile rule,
	// 						// this type of tile ONLY @ cartilemap corners
	// 				case 22:
	// 					new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
	// 					new_nodes[node_idx]->child_l_lk=&end_node;
	// 					new_nodes[node_idx]->child_bot_lk=&end_node;
	// 					// check adj tile along the field open dir
	// 						// right dir
	// 					if ((iter_r == 0 && iter_col==0) 
	// 						|| (iter_r == 1 && iter_col==0)
	// 						|| (iter_r == 2 && iter_col==0)
	// 						|| (iter_r == 0 && iter_col==1)
	// 						|| (iter_r == 2 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						)
	// 					{
	// 						unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (tile_vram_description[r_tile]==STREET)
	// 						{
	// 							new_nodes[node_idx]->child_r_lk= &end_node;
	// 						}
	// 					}
	// 					// checking on the top side
	// 					if ((iter_r == 2 && iter_col==0) 
	// 						|| (iter_r == 2 && iter_col==1)
	// 						|| (iter_r == 2 && iter_col==2)
	// 						|| (iter_r == 1 && iter_col==0)
	// 						|| (iter_r == 1 && iter_col==1)
	// 						|| (iter_r == 1 && iter_col==2)
	// 						)
	// 					{
	// 						unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
	// 						if (tile_vram_description[top_tile]==STREET)
	// 						{
	// 							new_nodes[node_idx]->child_top_lk= &end_node;
	// 						}
	// 					}

	// 					// check the middle tile of cartilemap,
	// 					// if the middle is street/field/garden/church,
	// 					// one/both of the city side of this tile will be open for field connection
	// 					if (tile_vram_description[mid_tile]== STREET
	// 						|| tile_vram_description[mid_tile]== GARDEN
	// 						|| tile_vram_description[mid_tile]== CHURCH
	// 						|| tile_vram_description[mid_tile]== FIELD
	// 						)
	// 					{
	// 						// city side @ b&l side
	// 						if (iter_r==0 && iter_col==0)
	// 						{
	// 							// position tl corner
	// 							new_nodes[node_idx]->child_bot_lk=NULL;
	// 						}
	// 						if (iter_r==0 && iter_col==2)
	// 						{
	// 							// position tr corner
	// 							// ? This not happends according to carcassonne graphic tile rule
	// 							new_nodes[node_idx]->child_bot_lk=NULL;
	// 							new_nodes[node_idx]->child_l_lk=NULL;
	// 						}
	// 						if (iter_r==2 && iter_col==0)
	// 						{
	// 							// pos bl corner
	// 							// nothing	
	// 						}
	// 						if (iter_r==2 && iter_col==2)
	// 						{
	// 							// pos br
	// 							new_nodes[node_idx]->child_l_lk=NULL;
	// 						}
	// 					}
	// 					break;
	// 				case 24: // a strand of field in the middle
	// 						// this tile always @ cartilemap corner positions.
	// 				case 25:
	// 					new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
	// 					new_nodes[node_idx]->child_top_lk=&end_node;
	// 					new_nodes[node_idx]->child_r_lk=&end_node;
	// 					new_nodes[node_idx]->child_bot_lk=&end_node;
	// 					new_nodes[node_idx]->child_l_lk=&end_node;
						
	// 					// Base on the position, the city side will be opened 
	// 					// to connect to the field
	// 					if (iter_r==0 && iter_col==0)
	// 					{
	// 						// position tl corner
	// 						// ? according to carcassonne graphic tile rule: 
	// 						//  only happens for case 25
	// 						new_nodes[node_idx]->child_bot_lk=NULL;
	// 						new_nodes[node_idx]->child_r_lk=NULL;
	// 					}
	// 					if (iter_r==0 && iter_col==2)
	// 					{
	// 						// position tr corner
	// 						// ? according to carcassonne graphic tile rule: 
	// 						//  only happens for case 24
	// 						new_nodes[node_idx]->child_bot_lk=NULL;
	// 						new_nodes[node_idx]->child_l_lk=NULL;
	// 					}
	// 					if (iter_r==2 && iter_col==0)
	// 					{
	// 						// pos bl corner
	// 						// ? according to carcassonne graphic tile rule: 
	// 						//  only happens for case 24
	// 						new_nodes[node_idx]->child_top_lk=NULL;
	// 						new_nodes[node_idx]->child_r_lk=NULL;
	// 					}
	// 					if (iter_r==2 && iter_col==2)
	// 					{
	// 						// pos br
	// 						// ? according to carcassonne graphic tile rule: 
	// 						//  only happens for case 25
	// 						new_nodes[node_idx]->child_top_lk=NULL;
	// 						new_nodes[node_idx]->child_l_lk=NULL;
	// 					}
	// 					break;
	// 				default:
	// 					// do nothing = no new node is created

	// 			}
	// 		}			
	// 	}
	// }
	// insert node, merge feature, delete the merged feature except the ref feature where everything is merged into.
		// insert,
	GAME_FEATURE_NODE_ptr copied_nodes[number_new_nodes];
	for (iter_r=0; iter_r<number_new_nodes; iter_r++)
	{
		copied_nodes[iter_r]= new_nodes[iter_r];
	}
		// after node inserted, it is deleted to NULL
	insert_nodes_into_existent_ftrs(field_feature_array, field_feature_array_sz,
							new_nodes, number_new_nodes);

	u32 iter_new_node=0, iter_ftr_arr=0, iter_meg_chk_arr=0;
		// init the flag arr
	for (iter_ftr_arr=0; iter_ftr_arr<field_feature_array_sz; iter_ftr_arr++)
	{
		idx_field_for_merg_chk_vs_idx_field_feature_arr[iter_ftr_arr]=0;
	}

	for (iter_ftr_arr=0; iter_ftr_arr<field_feature_array_sz; iter_ftr_arr++)
	{
		for (iter_new_node=0; iter_new_node<number_new_nodes; iter_new_node++)
		{
			DIRECTION find_dir;
			if(find_node(field_feature_array[iter_ftr_arr].root, copied_nodes[iter_new_node], &find_dir)!=NULL
				|| node_exist(field_feature_array[iter_ftr_arr].root, copied_nodes[iter_new_node]))
			{
				// field_for_merg_chk[iter_meg_chk_arr].root= field_feature_array[iter_ftr_arr].root;
				idx_field_for_merg_chk_vs_idx_field_feature_arr[iter_ftr_arr]=1;
			}
		}
		
	}
		//merge, delete merged features
	check_all_merge_possibilities_for_fields(field_feature_array, field_feature_array_sz, idx_field_for_merg_chk_vs_idx_field_feature_arr);

}

//=== 
// DEBUG VERSION 
// ===

GAME_FEATURE_NODE_ptr merging_features_debug (GAME_FEATURE_NODE_ptr feature_root_ref, GAME_FEATURE_NODE_ptr feature_root_2, unsigned char* debug_merg_tid, DIRECTION* debug_merg_dir, unsigned char* mrg_order)
{
    // return NULL, if no merge is done.
    // return pointer to the merged feature root, if merge is done

    if(feature_root_2 == NULL || feature_root_2->game_feature == END_FEATURE)
    {
        return NULL;
    }

    // start checking at the leaf-node of feature_root_2 against feature_root_ref
    merging_features_debug(feature_root_ref, feature_root_2->child_top_lk, debug_merg_tid, debug_merg_dir, mrg_order);
    merging_features_debug(feature_root_ref, feature_root_2->child_r_lk, debug_merg_tid, debug_merg_dir, mrg_order);
    merging_features_debug(feature_root_ref, feature_root_2->child_l_lk, debug_merg_tid, debug_merg_dir, mrg_order);
    merging_features_debug(feature_root_ref, feature_root_2->child_bot_lk, debug_merg_tid, debug_merg_dir, mrg_order);
        // at the current leaf-node, find its location in feature_root_ref
    DIRECTION child_direction_new_node = NA_DIR;
    GAME_FEATURE_NODE_ptr location_new_node = NULL;
// GAME_FEATURE_NODE_ptr find_node (GAME_FEATURE_NODE_ptr feature_root, GAME_FEATURE_NODE_ptr new_node, DIRECTION* child_direction)
    location_new_node = find_node(feature_root_ref, feature_root_2, &child_direction_new_node);

    if(location_new_node != NULL)
    {
        // node can be merged,
        switch(child_direction_new_node)
        {

            case TOP:
                if(
                    feature_root_2->child_bot_lk==NULL 
                    || feature_root_2->child_bot_lk->game_feature!=END_FEATURE
                    )
                {
                    // we do not care that the parent lk exists,
                    // because we check the position based on the carcasonne rule adjacent and match, 
                    // therefore no two different carcassonne tiles can be adjacent and match to the same tile at the same postion
                    
                    // start insert/link the new node to the feature structure
                    location_new_node->child_top_lk = feature_root_2;
                    // register the parent address and its direction inside the new_node
                    feature_root_2->parent_bot_lk = location_new_node;
                    // null the child in the opposite of found direction to null, 
                    // because it already has a parent in that direction
                    feature_root_2->child_bot_lk = NULL;
                    // null the existent parent lks of current node except the newly added parent direction, to avoid loop inside the structure
                        // 1 lk between two node defined by 1 parent lk (from child) and 1 child lk (from parent)
                    if (feature_root_2->parent_top_lk!=NULL)
                    {
                        feature_root_2->parent_top_lk->child_bot_lk = NULL;
                        feature_root_2->parent_top_lk = NULL;
                    }
                    if (feature_root_2->parent_r_lk!=NULL)
                    {
                        feature_root_2->parent_r_lk->child_l_lk = NULL;
                        feature_root_2->parent_r_lk = NULL;
                    }
                    if  (feature_root_2->parent_l_lk != NULL)
                    {
                        feature_root_2->parent_l_lk->child_r_lk = NULL;
                        feature_root_2->parent_l_lk = NULL;
                    }
                    // finish_features_linking (GAME_FEATURE_NODE_ptr new_node, GAME_FEATURE_NODE_ptr feature_root)
                    finish_features_linking(feature_root_2, feature_root_ref);
                        // DEBUG
                    debug_merg_tid[*mrg_order] = feature_root_2->car_tid;
                    debug_merg_dir[*mrg_order] = child_direction_new_node;
                    *mrg_order = *mrg_order + 1;
                    return feature_root_ref;
                }     
                break;
            case RIGHT:
                if(
                    (feature_root_2->child_l_lk==NULL
                    || feature_root_2->child_l_lk->game_feature!=END_FEATURE)
                     
                    )
                {
                    // NO NEED FOR THIS CHECK,
                    // IN REALITY IT CAN NOT HAPPEN, it is taken care by the `find_node`
                    // if (location_new_node->child_r_lk==NULL &&
                    // location_new_node->parent_r_lk==NULL)
                    // {
                        location_new_node->child_r_lk = feature_root_2;
                        feature_root_2->parent_l_lk = location_new_node;
                        // null the child in the opposite of found direction to null
                        feature_root_2->child_l_lk = NULL;
                        // null the existent parent lks of current node except the newly added parent direction, to avoid loop inside the structure
                        if(feature_root_2->parent_top_lk != NULL)
                        {
                            feature_root_2->parent_top_lk->child_bot_lk = NULL;
                            feature_root_2->parent_top_lk = NULL;
                        }
                        if (feature_root_2->parent_r_lk != NULL)
                        {
                            feature_root_2->parent_r_lk->child_l_lk = NULL;
                            feature_root_2->parent_r_lk = NULL;
                        }
                        if (feature_root_2->parent_bot_lk != NULL)
                        {
                            feature_root_2->parent_bot_lk->child_top_lk = NULL;
                            feature_root_2->parent_bot_lk = NULL;
                        }
                        // finish_features_linking (GAME_FEATURE_NODE_ptr new_node, GAME_FEATURE_NODE_ptr feature_root)
                        finish_features_linking(feature_root_2, feature_root_ref);
                            // DEBUG
                        debug_merg_tid[*mrg_order] = feature_root_2->car_tid;
                        debug_merg_dir[*mrg_order] = child_direction_new_node;
                        *mrg_order = *mrg_order + 1;
                    // }
                    
                    return feature_root_ref;
                }
                break;
            case BOT:
                if(
                    feature_root_2->child_top_lk==NULL
                    || feature_root_2->child_top_lk->game_feature!=END_FEATURE
                    )
                {
                    location_new_node->child_bot_lk = feature_root_2;
                    feature_root_2->parent_top_lk = location_new_node;
                    // null the child in the opposite of found direction to null
                    feature_root_2->child_top_lk = NULL;
                    // null the existent parent lks of current node except the newly added parent direction, to avoid loop inside the structure
                    if (feature_root_2->parent_r_lk != NULL)
                    {
                        feature_root_2->parent_r_lk->child_l_lk = NULL;
                        feature_root_2->parent_r_lk = NULL;
                    }
                    if (feature_root_2->parent_bot_lk != NULL)
                    {
                        feature_root_2->parent_bot_lk->child_top_lk = NULL;
                        feature_root_2->parent_bot_lk = NULL;
                    }
                    if (feature_root_2->parent_l_lk != NULL)
                    {
                        feature_root_2->parent_l_lk->child_r_lk = NULL;
                        feature_root_2->parent_l_lk = NULL;
                    }
                    // finish_features_linking (GAME_FEATURE_NODE_ptr new_node, GAME_FEATURE_NODE_ptr feature_root)
                    finish_features_linking(feature_root_2, feature_root_ref);
                        // DEBUG
                    debug_merg_tid[*mrg_order] = feature_root_2->car_tid;
                    debug_merg_dir[*mrg_order] = child_direction_new_node;
                    *mrg_order = *mrg_order + 1;
                    return feature_root_ref;
                }
                
                break;
            case LEFT:
                if(
                    feature_root_2->child_r_lk==NULL
                    || feature_root_2->child_r_lk->game_feature!=END_FEATURE
                    )
                {
                    location_new_node->child_l_lk = feature_root_2;
                    feature_root_2->parent_r_lk = location_new_node;
                    // null the child in the opposite of found direction to null
                    feature_root_2->child_r_lk = NULL;
                    // null the existent parent lks of current node except the newly added parent direction, to avoid loop inside the structure
                    if (feature_root_2->parent_top_lk != NULL)
                    {
                        feature_root_2->parent_top_lk->child_bot_lk = NULL;
                        feature_root_2->parent_top_lk = NULL;
                    }
                    if (feature_root_2->parent_bot_lk != NULL)
                    {
                        feature_root_2->parent_bot_lk->child_top_lk = NULL;
                        feature_root_2->parent_bot_lk = NULL;
                    }
                    if (feature_root_2->parent_l_lk != NULL)
                    {
                        feature_root_2->parent_l_lk->child_r_lk = NULL;
                        feature_root_2->parent_l_lk = NULL;
                    }
                    // finish_features_linking (GAME_FEATURE_NODE_ptr new_node, GAME_FEATURE_NODE_ptr feature_root)
                    finish_features_linking(feature_root_2, feature_root_ref);
                        // DEBUG
                    debug_merg_tid[*mrg_order] = feature_root_2->car_tid;
                    debug_merg_dir[*mrg_order] = child_direction_new_node;
                    *mrg_order = *mrg_order + 1;
                    return feature_root_ref;
                }
                break;
            default: // indicate ERROR
                return NULL;
            
        }
        return NULL;

    }
    
}

GAME_FEATURE_NODE_ptr delete_whole_feature_debug (GAME_FEATURE_NODE_ptr feature_root, unsigned char* debug_del, unsigned char* found_order)
{
    // must delete from leaf-node to root
    if(feature_root == NULL || feature_root->game_feature == END_FEATURE)
    {
        return NULL;
    }

    // if (feature_root->parent_top_lk == NULL)
    // {
        // the corresponding child direction might not NULL
        // = search in that direction
        feature_root->child_top_lk=delete_whole_feature_debug(feature_root->child_top_lk, debug_del, found_order);
    // }
    
    // if (feature_root->parent_r_lk == NULL)
    // {
        feature_root->child_r_lk=delete_whole_feature_debug(feature_root->child_r_lk, debug_del, found_order);
    // }

    // if (feature_root->parent_bot_lk == NULL)
    // {
        feature_root->child_bot_lk=delete_whole_feature_debug(feature_root->child_bot_lk, debug_del, found_order);
    // }

    // if (feature_root->parent_l_lk == NULL)
    // {
        feature_root->child_l_lk=delete_whole_feature_debug(feature_root->child_l_lk, debug_del, found_order);
    // }

    // before delete the node, must make sure that all of links to it from any exisitent parents are null, 
    // otherwise free() might be applied twice on the alread-freed node
    if(feature_root->parent_top_lk!=NULL)
    {
        feature_root->parent_top_lk->child_bot_lk = NULL;
    }
    if(feature_root->parent_r_lk!=NULL)
    {
        feature_root->parent_r_lk->child_l_lk = NULL;
    }
    if(feature_root->parent_bot_lk!=NULL)
    {
        feature_root->parent_bot_lk->child_top_lk = NULL;
    }
    if(feature_root->parent_l_lk!=NULL)
    {
        feature_root->parent_l_lk->child_r_lk = NULL;
    }

    // For debug purpose
    if (
        ((feature_root->parent_top_lk==NULL && feature_root->child_top_lk!=NULL)
        || (feature_root->parent_top_lk!=NULL && feature_root->child_top_lk==NULL)
        || (feature_root->parent_top_lk==NULL && feature_root->child_top_lk==NULL))
        && ((feature_root->parent_r_lk==NULL && feature_root->child_r_lk!=NULL)
        || (feature_root->parent_r_lk!=NULL && feature_root->child_r_lk==NULL)
        || (feature_root->parent_r_lk==NULL && feature_root->child_r_lk==NULL))
        && ((feature_root->parent_bot_lk==NULL && feature_root->child_bot_lk!=NULL)
        || (feature_root->parent_bot_lk!=NULL && feature_root->child_bot_lk==NULL)
        || (feature_root->parent_bot_lk==NULL && feature_root->child_bot_lk==NULL))
        && ((feature_root->parent_l_lk==NULL && feature_root->child_l_lk!=NULL)
        || (feature_root->parent_l_lk!=NULL && feature_root->child_l_lk==NULL)
        || (feature_root->parent_l_lk==NULL && feature_root->child_l_lk==NULL))
        )
    {
        debug_del[*found_order] =  feature_root->car_tid;
        *found_order = *found_order +1;
    }
    else
    {
        debug_del[*found_order] =  feature_root->car_tid;
    }
    free(feature_root);   
    return NULL;
}