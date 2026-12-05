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

// void create_field_nodes (unsigned short *cur_car_tile_map_asm_id, COORD_2D curr_tile_coord_wo_wrap,
//                         GAME_FEATURE_NODE_ptr fnodes_per_tile)
// {
//     u32 number_new_nodes =4;
// 	GAME_FEATURE_NODE_ptr new_nodes[number_new_nodes];
// 	new_nodes[0] = NULL;
// 	new_nodes[1] = NULL;
// 	new_nodes[2] = NULL;
// 	new_nodes[3] = NULL;

// 	int iter_col, iter_r, node_idx=0;

// 	for (iter_r = 0; iter_r < 3; iter_r++)
// 	{
// 		for (iter_col=0; iter_col<3; iter_col++)
// 		{
// 			unsigned short  tile_vram_id = cur_car_tile_map_asm_id[iter_r*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
// 			tile_type = tile_vram_description[tile_vram_id];
// 			COORD_2D car_coord;
// 			map_tile_to_ctile(curr_tile_coord_wo_wrap.x, curr_tile_coord_wo_wrap.y, &car_coord.x, &car_coord.y);
// 			COORD_2D node_coord;
// 			if (iter_r==0 && iter_col==0) // tl tile
// 			{
// 				node_coord.x=car_coord.x*2;
// 				node_coord.y=car_coord.y*2;
// 			}
// 			else if (iter_r==0 && iter_col==2) // tr tile
// 			{
// 				node_coord.x=car_coord.x*2+1;
// 				node_coord.y=car_coord.y*2;
// 			}
// 			else if (iter_r==2 && iter_col==0) // bl tile
// 			{
// 				node_coord.x=car_coord.x*2;
// 				node_coord.y=car_coord.y*2+1;
// 			}
// 			else if (iter_r==2 && iter_col==2) // br tile
// 			{
// 				node_coord.x=car_coord.x*2+1;
// 				node_coord.y=car_coord.y*2+1;
// 			}
			
// 				// middle tile of cartilemap for checking later
// 			unsigned short mid_tile = cur_car_tile_map_asm_id[1*3 + 1]+CAR_TILE_OFFSET_IN_VRAM;

// 			// ===
// 			// create nodes
			
// 			// only create/check node only at the corner
// 			if ((iter_r==0 && iter_col==0)
// 				|| (iter_r==0 && iter_col==2)
// 				|| (iter_r==2 && iter_col==0)
// 				|| (iter_r==2 && iter_col==2))
// 			{
// 				if (node_idx<number_new_nodes-1
// 					&& new_nodes[node_idx]!=NULL)
// 				{
// 					node_idx=node_idx+1;	
// 				}

// 				switch (tile_vram_id)
// 				{
// 					case 26: // GARDEN == FIELD
// 					case 27: // CHURCH == FIELD
// 					case 2: // FIELD, the only field type tile.
// 						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
						
// 						// checking on the top side
// 						if ((iter_r == 2 && iter_col==0) 
// 							|| (iter_r == 2 && iter_col==1)
// 							|| (iter_r == 2 && iter_col==2)
// 							|| (iter_r == 1 && iter_col==0)
// 							|| (iter_r == 1 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==2)
// 							)
// 						{
// 							unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (!valid_adj_for_field_node(top_tile))
// 							{
// 								new_nodes[node_idx]->child_top_lk= &end_node;
// 							}
// 						}

// 						// checking on the right side
// 						if ((iter_r == 0 && iter_col==0) 
// 							|| (iter_r == 1 && iter_col==0)
// 							|| (iter_r == 2 && iter_col==0)
// 							|| (iter_r == 0 && iter_col==1)
// 							|| (iter_r == 2 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==1)
// 							)
// 						{
// 							unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (!valid_adj_for_field_node(r_tile))
// 							{
// 								new_nodes[node_idx]->child_r_lk= &end_node;
// 							}
// 						}

// 						// checking on the bot side
// 						if ((iter_r == 0 && iter_col==0) 
// 							|| (iter_r == 0 && iter_col==1)
// 							|| (iter_r == 0 && iter_col==2)
// 							|| (iter_r == 1 && iter_col==0)
// 							|| (iter_r == 1 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==2)
// 							)
// 						{
// 							unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (!valid_adj_for_field_node(bot_tile))
// 							{
// 								new_nodes[node_idx]->child_bot_lk= &end_node;
// 							}
// 						}

// 						// checking on the left side
// 						if ((iter_r == 0 && iter_col==2) 
// 							|| (iter_r == 1 && iter_col==2)
// 							|| (iter_r == 2 && iter_col==2)
// 							|| (iter_r == 0 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==1)
// 							|| (iter_r == 2 && iter_col==1)
// 							)
// 						{
// 							unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (!valid_adj_for_field_node(l_tile))
// 							{
// 								new_nodes[node_idx]->child_l_lk= &end_node;
// 							}
// 						}
// 						break;
// 					case 23: // ONLY CITY (all open)
// 					case 14: // ONLY CITY (all open)
// 						// checking the middle tile of the cartilemap
// 						// unsigned short mid_tile = cur_car_tile_map_asm_id[1*3 + 1]+CAR_TILE_OFFSET_IN_VRAM;
// 						if (tile_vram_description[mid_tile]!=CITY)
// 						{
// 							// According to carcassonne tile map rule,
// 							// 1. the position of this tile should either be @
// 							// cartilemap corners or
// 							// cartile map edge middle.
// 							// 2. this city tile is ~ field node/tile
// 							new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
// 							new_nodes[node_idx]->child_top_lk=&end_node;
// 							new_nodes[node_idx]->child_r_lk=&end_node;
// 							new_nodes[node_idx]->child_bot_lk=&end_node;
// 							new_nodes[node_idx]->child_l_lk=&end_node;

// 							// check open/end dir condition 
// 							unsigned short same_row_right_tile = cur_car_tile_map_asm_id[iter_r*3 + 2]+CAR_TILE_OFFSET_IN_VRAM;
// 							unsigned short same_row_left_tile = cur_car_tile_map_asm_id[iter_r*3 + 0]+CAR_TILE_OFFSET_IN_VRAM;
// 							unsigned short same_col_top_tile = cur_car_tile_map_asm_id[0*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
// 							unsigned short same_col_bot_tile = cur_car_tile_map_asm_id[2*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
// 								// tile position @ cartilemap corner
// 							if (iter_r==0 && iter_col==0)
// 							{
// 								// tl corner
// 								if (is_city_and_field_tile(same_row_right_tile))
// 								{
// 									new_nodes[node_idx]->child_r_lk=NULL;
// 								}
// 								if (is_city_and_field_tile(same_col_bot_tile))
// 								{
// 									new_nodes[node_idx]->child_bot_lk=NULL;
// 								}
// 							}
// 							if (iter_r==0 && iter_col==2)
// 							{
// 								// tr corner
// 								if (is_city_and_field_tile(same_row_left_tile))
// 								{
// 									new_nodes[node_idx]->child_l_lk=NULL;
// 								}
// 								if (is_city_and_field_tile(same_col_bot_tile))
// 								{
// 									new_nodes[node_idx]->child_bot_lk=NULL;
// 								}
// 							}
// 							if (iter_r==2 && iter_col==2)
// 							{
// 								// br corner
// 								if (is_city_and_field_tile(same_row_left_tile))
// 								{
// 									new_nodes[node_idx]->child_l_lk=NULL;
// 								}
// 								if (is_city_and_field_tile(same_col_top_tile))
// 								{
// 									new_nodes[node_idx]->child_top_lk=NULL;
// 								}
// 							}
// 							if (iter_r==2 && iter_col==0)
// 							{
// 								// bl corner
// 								if (is_city_and_field_tile(same_row_right_tile))
// 								{
// 									new_nodes[node_idx]->child_r_lk=NULL;
// 								}
// 								if (is_city_and_field_tile(same_col_top_tile))
// 								{
// 									new_nodes[node_idx]->child_top_lk=NULL;
// 								}
// 							}
// 							if((iter_r==0 && iter_col==1)
// 								|| (iter_r==2 && iter_col==1)
// 								)
// 							{
// 								// middle t/b edge
// 								if (is_city_and_field_tile(same_row_right_tile)
// 									|| is_city_and_field_tile(same_row_left_tile)
// 									)
// 								{
// 									new_nodes[node_idx]->child_r_lk=NULL;
// 									new_nodes[node_idx]->child_l_lk=NULL;
// 								}
// 							}
// 							if((iter_r==1 && iter_col==0)
// 								|| (iter_r==1 && iter_col==2)
// 								)
// 							{
// 								// middle l/r edge
// 								if (is_city_and_field_tile(same_col_top_tile)
// 									|| is_city_and_field_tile(same_col_bot_tile)
// 									)
// 								{
// 									new_nodes[node_idx]->child_top_lk=NULL;
// 									new_nodes[node_idx]->child_bot_lk=NULL;
// 								}
// 							}	
// 						}
// 						break;
// 					case 15: // city+filed, field open r&bot
// 							// According to carcassonne graphic tile rule,
// 							// this type of tile ONLY @ cartilemap corners
// 					case 19:
// 						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
// 						new_nodes[node_idx]->child_top_lk=&end_node;
// 						new_nodes[node_idx]->child_l_lk=&end_node;
// 						// check adj tile along the field open dir
// 							// right dir
// 						if ((iter_r == 0 && iter_col==0) 
// 							|| (iter_r == 1 && iter_col==0)
// 							|| (iter_r == 2 && iter_col==0)
// 							|| (iter_r == 0 && iter_col==1)
// 							|| (iter_r == 2 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==1)
// 							)
// 						{
// 							unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (tile_vram_description[r_tile]==STREET)
// 							{
// 								new_nodes[node_idx]->child_r_lk= &end_node;
// 							}
// 						}
// 							// the bot dir
// 						if ((iter_r == 0 && iter_col==0) 
// 							|| (iter_r == 0 && iter_col==1)
// 							|| (iter_r == 0 && iter_col==2)
// 							|| (iter_r == 1 && iter_col==0)
// 							|| (iter_r == 1 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==2)
// 							)
// 						{
// 							unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (tile_vram_description[bot_tile]==STREET)
// 							{
// 								new_nodes[node_idx]->child_bot_lk= &end_node;
// 							}
// 						}

// 						// check the middle tile of cartilemap,
// 						// if the middle is street/field/garden/church,
// 						// one/both of the city side of this tile will be open for field connection
// 						if ( 
// 							tile_vram_description[mid_tile]== STREET
// 							|| tile_vram_description[mid_tile]== GARDEN
// 							|| tile_vram_description[mid_tile]== CHURCH
// 							|| tile_vram_description[mid_tile]== FIELD
// 							)
// 						{
// 							// city side @ t/l side
// 							if (iter_r==0 && iter_col==0)
// 							{
// 								// position tl corner
// 								// all city side must stay as `end_node`
// 							}
// 							if (iter_r==0 && iter_col==2)
// 							{
// 								// position tr corner
// 								new_nodes[node_idx]->child_l_lk=NULL;
// 							}
// 							if (iter_r==2 && iter_col==0)
// 							{
// 								// pos bl corner
// 								new_nodes[node_idx]->child_top_lk=NULL;
// 							}
// 							if (iter_r==2 && iter_col==2)
// 							{
// 								// pos br
// 								// ? This not happends according to carcassonne graphic tile rule
// 								new_nodes[node_idx]->child_top_lk=NULL;
// 								new_nodes[node_idx]->child_l_lk=NULL;
// 							}
// 						}
// 						break;
// 					case 16: // city+filed, field open bot&l
// 							// According to carcassonne graphic tile rule,
// 							// this type of tile ONLY @ cartilemap corners
// 					case 20:
// 						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
// 						new_nodes[node_idx]->child_top_lk=&end_node;
// 						new_nodes[node_idx]->child_r_lk=&end_node;
// 						// check adj tile along the field open dir
// 							// checking on the left side
// 						if ((iter_r == 0 && iter_col==2) 
// 							|| (iter_r == 1 && iter_col==2)
// 							|| (iter_r == 2 && iter_col==2)
// 							|| (iter_r == 0 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==1)
// 							|| (iter_r == 2 && iter_col==1)
// 							)
// 						{
// 							unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (tile_vram_description[l_tile]==STREET)
// 							{
// 								new_nodes[node_idx]->child_l_lk= &end_node;
// 							}
// 						}
// 							// the bot dir
// 						if ((iter_r == 0 && iter_col==0) 
// 							|| (iter_r == 0 && iter_col==1)
// 							|| (iter_r == 0 && iter_col==2)
// 							|| (iter_r == 1 && iter_col==0)
// 							|| (iter_r == 1 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==2)
// 							)
// 						{
// 							unsigned short bot_tile = cur_car_tile_map_asm_id[(iter_r+1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (tile_vram_description[bot_tile]==STREET)
// 							{
// 								new_nodes[node_idx]->child_bot_lk= &end_node;
// 							}
// 						}

// 						// check the middle tile of cartilemap,
// 						// if the middle is street/field/garden/church,
// 						// one/both of the city side of this tile will be open for field connection
// 						if (tile_vram_description[mid_tile]== STREET
// 							|| tile_vram_description[mid_tile]== GARDEN
// 							|| tile_vram_description[mid_tile]== CHURCH
// 							|| tile_vram_description[mid_tile]== FIELD
// 							)
// 						{
// 							// city side @ t/r side
// 							if (iter_r==0 && iter_col==0)
// 							{
// 								// position tl corner
// 								new_nodes[node_idx]->child_r_lk=NULL;
// 							}
// 							if (iter_r==0 && iter_col==2)
// 							{
// 								// position tr corner
// 								// nothing
// 							}
// 							if (iter_r==2 && iter_col==0)
// 							{
// 								// pos bl corner
// 								// ? This not happends according to carcassonne graphic tile rule
// 								new_nodes[node_idx]->child_top_lk=NULL;
// 								new_nodes[node_idx]->child_r_lk=NULL;
// 							}
// 							if (iter_r==2 && iter_col==2)
// 							{
// 								// pos br
// 								new_nodes[node_idx]->child_top_lk=NULL;
// 							}
// 						}
// 						break;
// 					case 17: // city+filed, field open t&l
// 							// According to carcassonne graphic tile rule,
// 							// this type of tile ONLY @ cartilemap corners
// 					case 21:
// 						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
// 						new_nodes[node_idx]->child_r_lk=&end_node;
// 						new_nodes[node_idx]->child_bot_lk=&end_node;
// 						// check adj tile along the field open dir
// 							// checking on the left side
// 						if ((iter_r == 0 && iter_col==2) 
// 							|| (iter_r == 1 && iter_col==2)
// 							|| (iter_r == 2 && iter_col==2)
// 							|| (iter_r == 0 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==1)
// 							|| (iter_r == 2 && iter_col==1)
// 							)
// 						{
// 							unsigned short l_tile = cur_car_tile_map_asm_id[iter_r*3 + iter_col-1]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (tile_vram_description[l_tile]==STREET)
// 							{
// 								new_nodes[node_idx]->child_l_lk= &end_node;
// 							}
// 						}
// 						// checking on the top side
// 						if ((iter_r == 2 && iter_col==0) 
// 							|| (iter_r == 2 && iter_col==1)
// 							|| (iter_r == 2 && iter_col==2)
// 							|| (iter_r == 1 && iter_col==0)
// 							|| (iter_r == 1 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==2)
// 							)
// 						{
// 							unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (tile_vram_description[top_tile]==STREET)
// 							{
// 								new_nodes[node_idx]->child_top_lk= &end_node;
// 							}
// 						}

// 						// check the middle tile of cartilemap,
// 						// if the middle is street/field/garden/church,
// 						// one/both of the city side of this tile will be open for field connection
// 						if (tile_vram_description[mid_tile]== STREET
// 							|| tile_vram_description[mid_tile]== GARDEN
// 							|| tile_vram_description[mid_tile]== CHURCH
// 							|| tile_vram_description[mid_tile]== FIELD
// 							)
// 						{
// 							// city side @ r&b side
// 							if (iter_r==0 && iter_col==0)
// 							{
// 								// position tl corner
// 								// ? This not happends according to carcassonne graphic tile rule
// 								new_nodes[node_idx]->child_r_lk=NULL;
// 								new_nodes[node_idx]->child_bot_lk=NULL;
// 							}
// 							if (iter_r==0 && iter_col==2)
// 							{
// 								// position tr corner
// 								new_nodes[node_idx]->child_bot_lk=NULL;
// 							}
// 							if (iter_r==2 && iter_col==0)
// 							{
// 								// pos bl corner
// 								new_nodes[node_idx]->child_r_lk=NULL;
// 							}
// 							if (iter_r==2 && iter_col==2)
// 							{
// 								// pos br
// 								// nothing
// 							}
// 						}
// 						break;
// 					case 18: // city+filed, field open t&r
// 							// According to carcassonne graphic tile rule,
// 							// this type of tile ONLY @ cartilemap corners
// 					case 22:
// 						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
// 						new_nodes[node_idx]->child_l_lk=&end_node;
// 						new_nodes[node_idx]->child_bot_lk=&end_node;
// 						// check adj tile along the field open dir
// 							// right dir
// 						if ((iter_r == 0 && iter_col==0) 
// 							|| (iter_r == 1 && iter_col==0)
// 							|| (iter_r == 2 && iter_col==0)
// 							|| (iter_r == 0 && iter_col==1)
// 							|| (iter_r == 2 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==1)
// 							)
// 						{
// 							unsigned short r_tile = cur_car_tile_map_asm_id[iter_r*3 + (iter_col+1)]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (tile_vram_description[r_tile]==STREET)
// 							{
// 								new_nodes[node_idx]->child_r_lk= &end_node;
// 							}
// 						}
// 						// checking on the top side
// 						if ((iter_r == 2 && iter_col==0) 
// 							|| (iter_r == 2 && iter_col==1)
// 							|| (iter_r == 2 && iter_col==2)
// 							|| (iter_r == 1 && iter_col==0)
// 							|| (iter_r == 1 && iter_col==1)
// 							|| (iter_r == 1 && iter_col==2)
// 							)
// 						{
// 							unsigned short top_tile = cur_car_tile_map_asm_id[(iter_r-1)*3 + iter_col]+CAR_TILE_OFFSET_IN_VRAM;
// 							if (tile_vram_description[top_tile]==STREET)
// 							{
// 								new_nodes[node_idx]->child_top_lk= &end_node;
// 							}
// 						}

// 						// check the middle tile of cartilemap,
// 						// if the middle is street/field/garden/church,
// 						// one/both of the city side of this tile will be open for field connection
// 						if (tile_vram_description[mid_tile]== STREET
// 							|| tile_vram_description[mid_tile]== GARDEN
// 							|| tile_vram_description[mid_tile]== CHURCH
// 							|| tile_vram_description[mid_tile]== FIELD
// 							)
// 						{
// 							// city side @ b&l side
// 							if (iter_r==0 && iter_col==0)
// 							{
// 								// position tl corner
// 								new_nodes[node_idx]->child_bot_lk=NULL;
// 							}
// 							if (iter_r==0 && iter_col==2)
// 							{
// 								// position tr corner
// 								// ? This not happends according to carcassonne graphic tile rule
// 								new_nodes[node_idx]->child_bot_lk=NULL;
// 								new_nodes[node_idx]->child_l_lk=NULL;
// 							}
// 							if (iter_r==2 && iter_col==0)
// 							{
// 								// pos bl corner
// 								// nothing	
// 							}
// 							if (iter_r==2 && iter_col==2)
// 							{
// 								// pos br
// 								new_nodes[node_idx]->child_l_lk=NULL;
// 							}
// 						}
// 						break;
// 					case 24: // a strand of field in the middle
// 							// this tile always @ cartilemap corner positions.
// 					case 25:
// 						new_nodes[node_idx]= create_node(node_coord.x, node_coord.y, tile_vram_id, NA_FEATURE, NA_DIR);
// 						new_nodes[node_idx]->child_top_lk=&end_node;
// 						new_nodes[node_idx]->child_r_lk=&end_node;
// 						new_nodes[node_idx]->child_bot_lk=&end_node;
// 						new_nodes[node_idx]->child_l_lk=&end_node;
						
// 						// Base on the position, the city side will be opened 
// 						// to connect to the field
// 						if (iter_r==0 && iter_col==0)
// 						{
// 							// position tl corner
// 							// ? according to carcassonne graphic tile rule: 
// 							//  only happens for case 25
// 							new_nodes[node_idx]->child_bot_lk=NULL;
// 							new_nodes[node_idx]->child_r_lk=NULL;
// 						}
// 						if (iter_r==0 && iter_col==2)
// 						{
// 							// position tr corner
// 							// ? according to carcassonne graphic tile rule: 
// 							//  only happens for case 24
// 							new_nodes[node_idx]->child_bot_lk=NULL;
// 							new_nodes[node_idx]->child_l_lk=NULL;
// 						}
// 						if (iter_r==2 && iter_col==0)
// 						{
// 							// pos bl corner
// 							// ? according to carcassonne graphic tile rule: 
// 							//  only happens for case 24
// 							new_nodes[node_idx]->child_top_lk=NULL;
// 							new_nodes[node_idx]->child_r_lk=NULL;
// 						}
// 						if (iter_r==2 && iter_col==2)
// 						{
// 							// pos br
// 							// ? according to carcassonne graphic tile rule: 
// 							//  only happens for case 25
// 							new_nodes[node_idx]->child_top_lk=NULL;
// 							new_nodes[node_idx]->child_l_lk=NULL;
// 						}
// 						break;
// 					default:
// 						// do nothing = no new node is created

// 				}
// 			}			
// 		}
// 	}
    
// }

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