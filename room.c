#include <stdlib.h>
#include "room.h"
#include <stdio.h>
#include <stdbool.h>
#include "types.h"
#include <string.h>
#include <player.h>


extern Status player_copy(Player *p1, const Player *p_initial);

/* ============================================================
 * Creation
 * ============================================================ */

Room *room_create(int id, const char *name, int width, int height)
{
    if (width <= 0)
    {
        width = 1;
    }
    if (height <= 0)
    {
        height = 1;
    }

    Room *board = malloc(sizeof(Room));
    if (board == NULL)
    {
        return NULL;
    }

    if (name == NULL)
    {
        name = "No Name Room";
    }
    board->name = malloc(strlen(name) + 1);
    if (board->name == NULL)
    {
        free(board);
        return NULL;
    }
    strcpy(board->name, name);
    board->id = id;
    board->width = width;
    board->height = height;
    board->floor_grid = NULL;
    board->portals = NULL;
    board->portal_count = 0;
    board->treasures = NULL;
    board->treasure_count = 0;
    board->pushables = NULL;
    board->pushable_count = 0;
    board->neighbors = NULL;
    board->neighbor_count = 0;
    board->switches = NULL;
    board->switch_count = 0;

    return board;
}

/* ============================================================
 * Basic Queries
 * ============================================================ */

int room_get_width(const Room *r)
{
    if (r == NULL)
    {
        return 0;
    }
    return r->width;
}

int room_get_height(const Room *r)
{
    if (r == NULL)
    {
        return 0;
    }
    return r->height;
}

int room_get_treasure_count(const Room *r)
{
    if (r == NULL)
    {
        return 0;
    }
    return r->treasure_count;   
}

/* ============================================================
 * Room Data Setters
 * ============================================================ */

/*
 * Ownership transfers to the room. Caller must not free floor_grid after this.
 * NULL is valid (implicit boundary walls).
 */
Status room_set_floor_grid(Room *r, bool *floor_grid)
{
    if (r == NULL)
    {
        return INVALID_ARGUMENT;
    }

    if (r->floor_grid != NULL)
    {
        free(r->floor_grid);
    }
    r->floor_grid = floor_grid;
    return OK;
}

/*
 * Ownership transfers to the room. The room takes the portals array directly.
 * Caller must not free portals after this.
 */
Status room_set_portals(Room *r, Portal *portals, int portal_count)
{
    if (r == NULL)
    {
        return INVALID_ARGUMENT;
    }

    if (portal_count > 0 && portals == NULL)
    {
        return INVALID_ARGUMENT;
    }

    if (r->portals != NULL)
    {
        for (int i = 0; i < r->portal_count; i++)
        {
            free(r->portals[i].name);
        }
        free(r->portals);
        r->portals = NULL;
        r->portal_count = 0;
    }

    r->portals = portals;
    r->portal_count = portal_count;
    return OK;
}

/*
 * Ownership transfers to the room. The room takes the treasures array directly.
 * Caller must not free treasures after this.
 */
Status room_set_treasures(Room *r, Treasure *treasures, int treasure_count)
{
    if (r == NULL)
    {
        return INVALID_ARGUMENT;
    }

    if (treasure_count > 0 && treasures == NULL)
    {
        return INVALID_ARGUMENT;
    }

    if (r->treasures != NULL)
    {
        for (int i = 0; i < r->treasure_count; i++)
        {
            free(r->treasures[i].name);
        }
        free(r->treasures);
        r->treasures = NULL;
        r->treasure_count = 0;
    }

    r->treasures = treasures;
    r->treasure_count = treasure_count;
    return OK;
}

/* ============================================================
 * Treasure Management
 * ============================================================ */

Status room_place_treasure(Room *r, const Treasure *treasure)
{
    if (r == NULL || treasure == NULL)
    {
        return INVALID_ARGUMENT;
    }

    Treasure *bigger_treasures = realloc(r->treasures, sizeof(Treasure) * (r->treasure_count + 1));
    if (bigger_treasures == NULL)
    {
        return NO_MEMORY;
    }
    r->treasures = bigger_treasures;
    r->treasures[r->treasure_count] = *treasure;
    r->treasure_count++;

    return OK;
}

int room_get_treasure_at(const Room *r, int x, int y)
{
    if (r == NULL)
    {
        return -1;
    }

    if (x < 0 || y < 0)
    {
        return -1;
    }
    if (x >= r->width || y >= r->height)
    {
        return -1;
    }

    for (int i = 0; i < r->treasure_count; i++)
    {
        if (r->treasures[i].x == x && r->treasures[i].y == y)
        {
            if (r->treasures[i].collected)
            {
                return -1;
            }
            return r->treasures[i].id;
        }
    }

    return -1;
}

/* ============================================================
 * Portals
 * ============================================================ */

int room_get_portal_destination(const Room *r, int x, int y)
{
    if (r == NULL)
    {
        return -1;
    }

    if (x < 0 || y < 0)
    {
        return -1;
    }
    if (x >= r->width || y >= r->height)
    {
        return -1;
    }

    for (int i = 0; i < r->portal_count; i++)
    {
        if (r->portals[i].x == x && r->portals[i].y == y)
        {
            return r->portals[i].target_room_id;
        }
    }

    return -1;
}

/* ============================================================
 * Walkability & Tile Classification
 * ============================================================ */

bool room_is_walkable(const Room *r, int x, int y)
{
    if (r == NULL)
    {
        return false;
    }

    if (x < 0 || y < 0)
    {
        return false;
    }
    if (x >= r->width || y >= r->height)
    {
        return false;
    }

    if (room_has_pushable_at(r, x, y, NULL))
    {
        return false;
    }

    if (r->floor_grid == NULL)
    {
        return (x > 0 && y > 0 && x < r->width - 1 && y < r->height - 1);
    }

    return r->floor_grid[y * r->width + x];
}

/* ============================================================
 * Tile Classification
 * ============================================================ */

RoomTileType treasure_tile(const Room *r, int x, int y, int *out_id)
{
    if (r == NULL)
    {
        return ROOM_TILE_INVALID;
    }

    for (int i = 0; i < r->treasure_count; i++)
    {
        if (r->treasures[i].x == x && r->treasures[i].y == y)
        {
            if (out_id != NULL && !r->treasures[i].collected)
            {
                *out_id = r->treasures[i].id;
            }
            if (r->treasures[i].collected)
            {
                return ROOM_TILE_FLOOR;
            }
            return ROOM_TILE_TREASURE;
        }
    }

    return 0;
}

RoomTileType room_classify_tile(const Room *r, int x, int y, int *out_id)
{
    if (r == NULL || x < 0 || y < 0 || x >= r->width || y >= r->height)
    {
        return ROOM_TILE_INVALID;
    }
    RoomTileType tile_type = treasure_tile(r, x, y, out_id);
    if (tile_type != 0)
    {
        return tile_type;
    }
    for (int i = 0; i < r->portal_count; i++)
    {
        if (r->portals[i].x == x && r->portals[i].y == y)
        {
            if (out_id != NULL)
            {
                *out_id = r->portals[i].target_room_id;
            }
            return ROOM_TILE_PORTAL;
        }
    }
    for (int i = 0; i < r->pushable_count; i++)
{
    if (r->pushables[i].x == x && r->pushables[i].y == y)
    {
        if (out_id != NULL)
        {
            *out_id = i;  
        }
        return ROOM_TILE_PUSHABLE;
    }
}
    if (room_is_walkable(r, x, y))
    {
        return ROOM_TILE_FLOOR;
    }
    return ROOM_TILE_WALL;
}

/* ============================================================
 * Rendering
 * ============================================================ */

Status room_render(const Room *r, const Charset *charset, char *buffer, int buffer_width, int buffer_height)
{
    if (r == NULL || charset == NULL || buffer == NULL)
    {
        return INVALID_ARGUMENT;
    }
    if (buffer_width != r->width || buffer_height != r->height)
    {
        return INVALID_ARGUMENT;
    }

    int out_id = r->id;
    for (int y = 0; y < r->height; y++)
    {
        for (int x = 0; x < r->width; x++)
        {
            int i = y * r->width + x;
            RoomTileType tile_type = room_classify_tile(r, x, y, &out_id);
            if (tile_type == ROOM_TILE_WALL)
            {
                buffer[i] = charset->wall;
            }
            else if (tile_type == ROOM_TILE_FLOOR)
            {
                buffer[i] = charset->floor;
            }
            else if (tile_type == ROOM_TILE_TREASURE)
            {
                buffer[i] = charset->treasure;
            }
            else if (tile_type == ROOM_TILE_PUSHABLE)
            {
                buffer[i] = charset->pushable;
            }
            else
            {
                buffer[i] = charset->portal;
            }
        }
    }
    return OK;
}

/* ============================================================
 * Entry Position
 * ============================================================ */

Status room_get_start_position(const Room *r, int *x_out, int *y_out)
{
    if (r == NULL || x_out == NULL || y_out == NULL)
    {
        return INVALID_ARGUMENT;
    }

    if (r->portal_count > 0)
    {
        *x_out = r->portals[0].x;
        *y_out = r->portals[0].y;
        return OK;
    }

    for (int y = 1; y < r->height - 1; y++)
    {
        for (int x = 1; x < r->width - 1; x++)
        {
            if (room_is_walkable(r, x, y))
            {
                *x_out = x;
                *y_out = y;
                return OK;
            }
        }
    }

    return ROOM_NOT_FOUND;
}

/* ============================================================
 * Destruction
 * ============================================================ */

void room_destroy(Room *r)
{
    if (r == NULL)
    {
        return;
    }

    if (r->portals != NULL)
    {
        for (int i = 0; i < r->portal_count; i++)
        {
            free(r->portals[i].name);
        }
        free(r->portals);
    }

    if (r->treasures != NULL)
    {
        for (int i = 0; i < r->treasure_count; i++)
        {
            free(r->treasures[i].name);
        }
        free(r->treasures);
    }

    if (r->pushables != NULL)
    {
        free(r->pushables);
    }

    if (r->switches != NULL)
    {
        free(r->switches);
    }

    if (r->neighbors != NULL)
    {
        free(r->neighbors);
    }

    if (r->floor_grid != NULL)
    {
        free(r->floor_grid);
    }

    if (r->name != NULL)
    {
        free(r->name);
    }

    free(r);
}

/* ============================================================
 * Additional A2 Functions
 * ============================================================ */

int room_get_id(const Room *r)
{
    if (r == NULL)
    {
        return -1;
    }
    return r->id;
}

Status room_pick_up_treasure(Room *r, int treasure_id, Treasure **treasure_out)
{
    if (r == NULL || treasure_out == NULL)
    {
        return INVALID_ARGUMENT;
    }
    if (treasure_id < 0)
    {
        return INVALID_ARGUMENT;
    }

    for (int i = 0; i < r->treasure_count; i++)
    {
        if (r->treasures[i].id == treasure_id)
        {
            if (r->treasures[i].collected)
            {
                return INVALID_ARGUMENT;
            }
            r->treasures[i].collected = true;
            *treasure_out = &r->treasures[i];
            return OK;
        }
    }
    return ROOM_NOT_FOUND;
}

void destroy_treasure(Treasure *t)
{
    if (t == NULL)
    {
        return;
    }
    if (t->name != NULL)
    {
        free(t->name);
    }
    free(t);
}

/* ============================================================
 * Pushables
 * ============================================================ */

bool room_has_pushable_at(const Room *r, int x, int y, int *pushable_idx_out)
{
    if (r == NULL)
    {
        return false;
    }
    for (int i = 0; i < r->pushable_count; i++)
    {
        if (r->pushables[i].x == x && r->pushables[i].y == y)
        {
            if (pushable_idx_out != NULL)
            {
                *pushable_idx_out = i;
            }
            return true;
        }
    }
    return false;
}

Status room_try_push(Room *r, int pushable_idx, Direction dir)
{
    if (r == NULL || pushable_idx < 0 || pushable_idx >= r->pushable_count)
    {
        return INVALID_ARGUMENT;
    }
    if (dir != DIR_NORTH && dir != DIR_SOUTH && dir != DIR_EAST && dir != DIR_WEST)
    {
        return INVALID_ARGUMENT;
    }

    Pushable *block = &r->pushables[pushable_idx];
    int new_x = block->x;
    int new_y = block->y;

    if (dir == DIR_NORTH)
    {
        new_y -= 1;
    }
    else if (dir == DIR_SOUTH)
    {
        new_y += 1;
    }
    else if (dir == DIR_EAST)
    {
        new_x += 1;
    }
    else if (dir == DIR_WEST)
    {
        new_x -= 1;
    }

    if (!room_is_walkable(r, new_x, new_y) || room_has_pushable_at(r, new_x, new_y, NULL) || room_get_portal_destination(r, new_x, new_y)!=-1 || room_get_treasure_at(r, new_x, new_y)!=-1)
    {
        return ROOM_IMPASSABLE;
    }

    block->x = new_x;
    block->y = new_y;
    return OK;
}

    
//a3 addons

Status room_reset(Room* r1, Player* p1, Player* player_inital){

    for (int i = 0; i < r1->pushable_count; i++)
    {
        r1->pushables[i].x = r1->pushables[i].initial_x;
        r1->pushables[i].y = r1->pushables[i].initial_y;
    }
    for (int j = 0; j < r1->treasure_count; j++)
    {
        r1->treasures[j].collected = false;
    }
    return player_copy(p1,player_inital);
}
