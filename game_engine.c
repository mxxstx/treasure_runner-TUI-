#include "game_engine.h"
#include "world_loader.h"
#include "graph.h"
#include "room.h"
#include "player.h"
#include "types.h"

#include <stdlib.h>

static bool *portal_travel_ptr(void)
{
    static bool portal_travel = false;
    return &portal_travel;
}

void game_engine_set_portal_travel(bool value)
{
    *portal_travel_ptr() = value;
}

Room *find_room_by_id_from_graph(Graph *graph, int room_id, int num_of_rooms)
{
    Room **r = NULL;
    GraphStatus status = graph_get_all_payloads(graph, (const void *const **)&r, &num_of_rooms);
    if (status != GRAPH_STATUS_OK || r == NULL)
    {
        return NULL;
    }
    for (int i = 0; i < num_of_rooms; i++)
    {
        if (r[i]->id == room_id)
        {
            return r[i];
        }
    }
    return NULL;
}

Room *game_engine_find_room_by_id(GameEngine *eng, int room_id)
{
    if (!eng || !eng->graph)
    {
        return NULL;
    }

    return find_room_by_id_from_graph(
        eng->graph,
        room_id,
        eng->room_count
    );
}

Status game_engine_create(const char *config_file_path, GameEngine **engine_out)
{
    if (config_file_path == NULL)
    {
        return INVALID_ARGUMENT;
    }
    if (engine_out == NULL)
    {
        return INVALID_ARGUMENT;
    }

    GameEngine *eng = malloc(sizeof(GameEngine));
    if (eng == NULL)
    {
        return NO_MEMORY;
    }

    Graph *graph = NULL;
    int num_rooms = 0;
    Room *first_room = NULL;
    Charset charset;

    Status load_status = loader_load_world(config_file_path, &graph, &first_room, &num_rooms, &charset);
    if (load_status != OK)
    {
        free(eng);
        return load_status;
    }

    int startx = 0;
    int starty = 0;
    room_get_start_position(first_room, &startx, &starty);

    eng->graph            = graph;
    eng->charset          = charset;
    eng->initial_room_id  = first_room->id;
    eng->initial_player_x = startx;
    eng->initial_player_y = starty;
    eng->room_count       = num_rooms;

    Status player_state = player_create(
        eng->initial_room_id,
        eng->initial_player_x,
        eng->initial_player_y,
        &eng->player
    );
    if (player_state != OK)
    {
        graph_destroy(eng->graph);
        free(eng);
        return NO_MEMORY;
    }

    *engine_out = eng;
    return OK;
}

void game_engine_destroy(GameEngine *eng)
{
    if (eng == NULL)
    {
        return;
    }
    player_destroy(eng->player);
    graph_destroy(eng->graph);
    free(eng);
}

const Player *game_engine_get_player(const GameEngine *eng)
{
    if (eng == NULL)
    {
        return NULL;
    }
    return eng->player;
}

Status game_engine_move_player(GameEngine *eng, Direction dir)
{
    if (eng == NULL)
    {
        return INVALID_ARGUMENT;
    }

    /* compute destination without modifying player yet */
    int temp_x = eng->player->x;
    int temp_y = eng->player->y;

    if (dir == DIR_NORTH)
    {
        temp_y -= 1;
    }
    else if (dir == DIR_SOUTH)
    {
        temp_y += 1;
    }
    else if (dir == DIR_EAST)
    {
        temp_x += 1;
    }
    else if (dir == DIR_WEST)
    {
        temp_x -= 1;
    }
    else
    {
        return INVALID_ARGUMENT;
    }

    Room *r = find_room_by_id_from_graph(eng->graph, eng->player->room_id, eng->room_count);
    if (r == NULL)
    {
        return ROOM_NOT_FOUND;
    }
    int pushable_idx = -1;
    if (room_has_pushable_at(r, temp_x, temp_y, &pushable_idx))
    {
        Status push_result = room_try_push(r, pushable_idx, dir);
        if (push_result != OK)
        {
            return ROOM_IMPASSABLE;
        }
    
    }

    if (!room_is_walkable(r, temp_x, temp_y))
    {
        return ROOM_IMPASSABLE;
    }


    eng->player->x = temp_x;
    eng->player->y = temp_y;

    int treasure_id = room_get_treasure_at(r, eng->player->x, eng->player->y);
    if (treasure_id != -1)
    {
        Treasure *picked = NULL;
        if (room_pick_up_treasure(r, treasure_id, &picked) == OK && picked != NULL)
        {
            player_try_collect(eng->player, picked);
            return OK;
        }
    }

    /* check for portal — teleport player to destination room start position */
    int dest_room_id = room_get_portal_destination(r, eng->player->x, eng->player->y);
    if (dest_room_id != -1 && *portal_travel_ptr())
    {
        eng->player->room_id = dest_room_id;
        if (dest_room_id != r->id)
        {
            Room *dest_room = find_room_by_id_from_graph(eng->graph, dest_room_id, eng->room_count);
            if (dest_room != NULL)
            {
                int land_x = 0;
                int land_y = 0;
                room_get_start_position(dest_room, &land_x, &land_y);
                eng->player->x = land_x;
                eng->player->y = land_y;
                *portal_travel_ptr() = false;
                return OK;
            }
        }
    }

    return OK;
}

Status game_engine_get_room_count(const GameEngine *eng, int *count_out)
{
    if (eng == NULL)
    {
        return INVALID_ARGUMENT;
    }
    if (count_out == NULL)
    {
        return NULL_POINTER;
    }
    *count_out = eng->room_count;
    return OK;
}

Status game_engine_get_room_dimensions(const GameEngine *eng, int *width_out, int *height_out)
{
    if (eng == NULL)
    {
        return INVALID_ARGUMENT;
    }
    if (width_out == NULL || height_out == NULL)
    {
        return NULL_POINTER;
    }

    Room *r = find_room_by_id_from_graph(eng->graph, eng->player->room_id, eng->room_count);
    if (r == NULL)
    {
        return GE_NO_SUCH_ROOM;
    }

    *width_out  = r->width;
    *height_out = r->height;
    return OK;
}

Status game_engine_reset(GameEngine *eng)
{
    if (eng == NULL)
    {
        return INVALID_ARGUMENT;
    }

    Room **rooms = NULL;
    GraphStatus gs = graph_get_all_payloads(eng->graph, (const void *const **)&rooms, &eng->room_count);
    if (gs != GRAPH_STATUS_OK)
    {
        return INTERNAL_ERROR;
    }

    for (int i = 0; i < eng->room_count; i++)
    {
        Room *r = rooms[i];

        for (int j = 0; j < r->pushable_count; j++)
        {
            r->pushables[j].x = r->pushables[j].initial_x;
            r->pushables[j].y = r->pushables[j].initial_y;
        }

        for (int j = 0; j < r->treasure_count; j++)
        {
            r->treasures[j].collected = false;
        }
    }

    return player_reset_to_start(
        eng->player,
        eng->initial_room_id,
        eng->initial_player_x,
        eng->initial_player_y
    );
}

Status game_engine_render_current_room(const GameEngine *eng, char **str_out)
{
    if (eng == NULL)
    {
        return INVALID_ARGUMENT;
    }
    if (str_out == NULL)
    {
        return NULL_POINTER;
    }

    Room *r = find_room_by_id_from_graph(eng->graph, eng->player->room_id, eng->room_count);
    if (r == NULL)
    {
        return GE_NO_SUCH_ROOM;
    }

    int width  = r->width;
    int height = r->height;

    char *buffer = malloc(sizeof(char) * width * height);
    if (buffer == NULL)
    {
        return NO_MEMORY;
    }

    Status rs = room_render(r, &eng->charset, buffer, width, height);
    if (rs != OK)
    {
        free(buffer);
        return INTERNAL_ERROR;
    }

    /* overlay player */
    buffer[eng->player->y * width + eng->player->x] = eng->charset.player;

    *str_out = malloc((size_t)height * ((size_t)width + 1) + 1);
    if (*str_out == NULL)
    {
        free(buffer);
        return NO_MEMORY;
    }

    int k = 0;
    for (int i = 0; i < height * width; i++)
    {
        if (buffer[i] == eng->charset.wall)
        {
            (*str_out)[k] = '#';
        }
        else if (buffer[i] == eng->charset.floor)
        {
            (*str_out)[k] = '.';
        }
        else if (buffer[i] == eng->charset.treasure)
        {
            (*str_out)[k] = '$';
        }
        else if (buffer[i] == eng->charset.portal)
        {
            (*str_out)[k] = 'X';
        }
        else if (buffer[i] == eng->charset.pushable)
        {
            (*str_out)[k] = 'P';
        }
        else if (buffer[i] == eng->charset.player)
        {
            (*str_out)[k] = '@';
        }
        else
        {
            (*str_out)[k] = buffer[i];
        }
        k++;
        if ((i + 1) % width == 0)
        {
            (*str_out)[k] = '\n';
            k++;
        }
    }
    (*str_out)[k] = '\0';

    free(buffer);
    return OK;
}

Status game_engine_render_room(const GameEngine *eng, int room_id, char **str_out)
{
    if (eng == NULL)
    {
        return INVALID_ARGUMENT;
    }
    if (str_out == NULL)
    {
        return NULL_POINTER;
    }

    Room *r = find_room_by_id_from_graph(eng->graph, room_id, eng->room_count);
    if (r == NULL)
    {
        return GE_NO_SUCH_ROOM;
    }

    int width  = r->width;
    int height = r->height;

    char *buffer = malloc(sizeof(char) * width * height);
    if (buffer == NULL)
    {
        return NO_MEMORY;
    }

    Status rs = room_render(r, &eng->charset, buffer, width, height);
    if (rs != OK)
    {
        free(buffer);
        return INTERNAL_ERROR;
    }

    *str_out = malloc((size_t)height * ((size_t)width + 1) + 1);
    if (*str_out == NULL)
    {
        free(buffer);
        return NO_MEMORY;
    }

    int k = 0;
    for (int i = 0; i < height * width; i++)
    {
        (*str_out)[k] = buffer[i];
        k++;
        if ((i + 1) % width == 0)
        {
            (*str_out)[k] = '\n';
            k++;
        }
    }
    (*str_out)[k] = '\0';

    free(buffer);
    return OK;
}

Status game_engine_get_room_ids(const GameEngine *eng, int **ids_out, int *count_out)
{
    if (eng == NULL)
    {
        return INVALID_ARGUMENT;
    }
    if (ids_out == NULL || count_out == NULL)
    {
        return NULL_POINTER;
    }

    const void *const *payloads = NULL;
    int num_of_rooms = 0;

    GraphStatus gs = graph_get_all_payloads(eng->graph, &payloads, &num_of_rooms);
    if (gs != GRAPH_STATUS_OK)
    {
        return INTERNAL_ERROR;
    }

    int *ids = malloc(sizeof(int) * (size_t)num_of_rooms);
    if (ids == NULL)
    {
        return NO_MEMORY;
    }

    for (int i = 0; i < num_of_rooms; i++)
    {
        const Room *r = (const Room *)payloads[i];
        ids[i] = r->id;
    }

    *ids_out   = ids;
    *count_out = num_of_rooms;
    return OK;
}

void game_engine_free_string(void *ptr)
{
    free(ptr);
}

// #a3 additions

int game_engine_get_initial_room_id(const GameEngine *eng)
{
    if (eng == NULL) return -1;
    return eng->initial_room_id;
}

int game_engine_get_total_treasure_count(const GameEngine *eng)
{
    const void *const *payloads = NULL;
    int cnt = 0;

    GraphStatus payloadstatus = graph_get_all_payloads(eng->graph, &payloads, &cnt);

    if (payloadstatus != GRAPH_STATUS_OK)
    {
        return -1;
    }

    int total_treasure_count = 0;
    for (int i = 0; i < cnt; i++)
    {
        const Room *r = (const Room *)payloads[i];
        total_treasure_count += r->treasure_count;
    }

    return total_treasure_count;
}