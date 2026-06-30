#include <stdlib.h>
#include "player.h"

/* ============================================================
 * Lifecycle
 * ============================================================ */

Status player_create(int initial_room_id, int initial_x, int initial_y, Player **player_out)
{
    if (player_out == NULL)
    {
        return INVALID_ARGUMENT;
    }

    Player *p = malloc(sizeof(Player));
    if (p == NULL)
    {
        return NO_MEMORY;
    }

    p->x                  = initial_x;
    p->y                  = initial_y;
    p->room_id            = initial_room_id;
    p->collected_treasures = NULL;
    p->collected_count    = 0;

    *player_out = p;
    return OK;
}

void player_destroy(Player *p)
{
    if (p == NULL)
    {
        return;
    }
    /* player does not own the treasures themselves, only the pointer array */
    free(p->collected_treasures);
    free(p);
}

/* ============================================================
 * Position and Room State
 * ============================================================ */

int player_get_room(const Player *p)
{
    if (p == NULL)
    {
        return -1;
    }
    return p->room_id;
}

Status player_get_position(const Player *p, int *x_out, int *y_out)
{
    if (p == NULL || x_out == NULL || y_out == NULL)
    {
        return INVALID_ARGUMENT;
    }
    *x_out = p->x;
    *y_out = p->y;
    return OK;
}

Status player_set_position(Player *p, int x, int y)
{
    if (p == NULL)
    {
        return INVALID_ARGUMENT;
    }
    p->x = x;
    p->y = y;
    return OK;
}

Status player_move_to_room(Player *p, int new_room_id)
{
    if (p == NULL)
    {
        return INVALID_ARGUMENT;
    }
    p->room_id = new_room_id;
    return OK;
}

/* ============================================================
 * Reset
 * ============================================================ */

Status player_reset_to_start(Player *p, int starting_room_id, int start_x, int start_y)
{
    if (p == NULL)
    {
        return INVALID_ARGUMENT;
    }

    /*
     * The room is responsible for resetting treasure->collected flags.
     * The player just clears its borrowed pointer array.
     */
    free(p->collected_treasures);
    p->collected_treasures = NULL;
    p->collected_count     = 0;

    p->room_id = starting_room_id;
    p->x       = start_x;
    p->y       = start_y;

    return OK;
}

/* ============================================================
 * Treasure Collection
 * ============================================================ */

Status player_try_collect(Player *p, Treasure *treasure)
{
    if (p == NULL || treasure == NULL)
    {
        return NULL_POINTER;
    }

    if (player_has_collected_treasure(p, treasure->id))
    {
        return INVALID_ARGUMENT;
    }

    Treasure **new_array = realloc(p->collected_treasures, sizeof(Treasure *) * (size_t)(p->collected_count + 1));
    if (new_array == NULL)
    {
        return NO_MEMORY;
    }

    p->collected_treasures = new_array;
    p->collected_treasures[p->collected_count] = treasure;
    p->collected_count++;
    treasure->collected = true;

    return OK;
}

bool player_has_collected_treasure(const Player *p, int treasure_id)
{
    if (p == NULL || treasure_id < 0)
    {
        return false;
    }
    for (int i = 0; i < p->collected_count; i++)
    {
        if (p->collected_treasures[i]->id == treasure_id)
        {
            return true;
        }
    }
    return false;
}

int player_get_collected_count(const Player *p)
{
    if (p == NULL)
    {
        return 0;
    }
    return p->collected_count;
}

const Treasure *const *player_get_collected_treasures(const Player *p, int *count_out)
{
    if (p == NULL || count_out == NULL)
    {
        return NULL;
    }
    *count_out = p->collected_count;
    return (const Treasure *const *)p->collected_treasures;
}

// a3 addons

extern Status player_copy(Player *p1, const Player *p_initial)
{
    if (p1 == NULL || p_initial == NULL)
    {
        return INVALID_ARGUMENT;
    }

    if (p1 == p_initial)
    {
        return OK;
    }

    p1->room_id = p_initial->room_id;
    p1->x = p_initial->x;
    p1->y = p_initial->y;
    p1->collected_count = p_initial->collected_count;

    // Free existing array if any
    if(p1->collected_treasures!=NULL)
    {
        free(p1->collected_treasures);
    }

    if (p_initial->collected_count > 0)
    {
        p1->collected_treasures = malloc(sizeof(Treasure *) * (size_t)p_initial->collected_count);
        if (p1->collected_treasures == NULL)
        {
            return NO_MEMORY;
        }
        for (int i = 0; i < p_initial->collected_count; i++)
        {
            p1->collected_treasures[i] = p_initial->collected_treasures[i];
        }
    }
    else
    {
        p1->collected_treasures = NULL;
    }

    return OK;
}