#include "world_loader.h"
#include "types.h"
#include "datagen.h"
#include "room.h"
#include "graph.h"
#include <stdlib.h>
#include <string.h>

typedef struct Graph Graph;

int room_graph_compare(const void *a, const void *b)
{
    const Room *ra = a;
    const Room *rb = b;
    if (ra->id < rb->id) return -1;
    if (ra->id > rb->id) return 1;
    return 0;
}

Room *find_room_given_id(int id, Room **rooms, int room_count)
{
    for (int i = 0; i < room_count; i++)
    {
        if (rooms[i]->id == id)
        {
            return rooms[i];
        }
    }
    return NULL;


}

void dg_charstet_to_charset(const DG_Charset *dg_charset, Charset *charset)
{
    charset->wall     = dg_charset->wall;
    charset->floor    = dg_charset->floor;
    charset->portal   = dg_charset->portal;
    charset->treasure = dg_charset->treasure;
    charset->player   = dg_charset->player;
    charset->pushable = dg_charset->pushable;
}

Portal *allocated_portals(DG_Portal *dg_portals, int count)
{
    Portal *portals = malloc(sizeof(Portal) * count);
    if (portals == NULL)
    {
        return NULL;
    }
    for (int i = 0; i < count; i++)
    {
        portals[i].id = dg_portals[i].id;
        portals[i].x = dg_portals[i].x;
        portals[i].y = dg_portals[i].y;
        portals[i].target_room_id = dg_portals[i].neighbor_id;
        const char *pname = "unnamed_portal";
        portals[i].name = malloc(strlen(pname) + 1);
        if (portals[i].name == NULL)
        {
            for (int j = 0; j < i; j++) free(portals[j].name);
            free(portals);
            return NULL;
        }
        strcpy(portals[i].name, pname);
    }
    return portals;
}

Treasure *allocated_treasures(DG_Treasure *dg_treasures, int count)
{
    Treasure *treasures = malloc(sizeof(Treasure) * count);
    if (treasures == NULL)
    {
        return NULL;
    }
    for (int i = 0; i < count; i++)
    {
        treasures[i].id = dg_treasures[i].global_id;
        treasures[i].x = dg_treasures[i].x;
        treasures[i].y = dg_treasures[i].y;
        treasures[i].collected = false;
        const char *tname = "unnamed_treasure";
        treasures[i].name = malloc(strlen(tname) + 1);
        if (treasures[i].name == NULL)
        {
            for (int j = 0; j < i; j++) free(treasures[j].name);
            free(treasures);
            return NULL;
        }
        strcpy(treasures[i].name, tname);
    }
    return treasures;
}

Pushable *allocated_pushables(DG_Pushable *dg_pushables, int count)
{
    Pushable *pushables = malloc(sizeof(Pushable) * count);
    if (pushables == NULL)
    {
        return NULL;
    }
    for (int i = 0; i < count; i++)
    {
        pushables[i].id = dg_pushables[i].id;
        pushables[i].x = dg_pushables[i].x;
        pushables[i].y = dg_pushables[i].y;
        pushables[i].initial_x = dg_pushables[i].x;
        pushables[i].initial_y = dg_pushables[i].y;
        const char *pname = "unnamed_pushable";
        pushables[i].name = malloc(strlen(pname) + 1);
        if (pushables[i].name == NULL)
        {
            for (int j = 0; j < i; j++) free(pushables[j].name);
            free(pushables);
            return NULL;
        }
        strcpy(pushables[i].name, pname);
    }
    return pushables;
}

void stop_flow(Room **rooms, Graph *graph){
    free(rooms);
    graph_destroy(graph);
    stop_datagen();
}

bool *floor_grid_allocation(DG_Room dg_room){
    int grid_size = dg_room.width * dg_room.height;
    bool *floor_grid_copy = malloc(sizeof(bool) * grid_size);
    if (floor_grid_copy == NULL)
    {
        return NULL;
    }
    memcpy(floor_grid_copy, dg_room.floor_grid, sizeof(bool) * grid_size);
    return floor_grid_copy;

}

void connect_rooms_via_portals(Graph *graph, Room **rooms, int num_rooms){
    for (int i = 0; i < num_rooms; i++)
    {
        for (int j = 0; j < rooms[i]->portal_count; j++)
        {
            int target = rooms[i]->portals[j].target_room_id;
            if (target != -1)
            {
                Room *dest = find_room_given_id(target, rooms, num_rooms);
                if (dest != NULL)
                {
                    graph_connect(graph, rooms[i], dest);
                }
            }
        }
    }

}

bool datagen_set_portal(DG_Room dg_room, Room *room){
    Portal *portals = NULL;
        if (dg_room.portal_count > 0)
        {
            portals = allocated_portals(dg_room.portals, dg_room.portal_count);
            if (portals == NULL)
            {
                return false;
            }
        }
        room_set_portals(room, portals, dg_room.portal_count);
    return true;
}



Status loader_load_world(const char *config_file, Graph **graph_out, Room **first_room_out, int *num_rooms_out, Charset *charset_out)
{
    if (config_file == NULL|| graph_out == NULL || first_room_out == NULL || num_rooms_out == NULL || charset_out == NULL)
    {
        return INVALID_ARGUMENT;
    }

    int s = start_datagen(config_file);
    if (s == -1)
    {
        return WL_ERR_CONFIG;
    }
    if (s != 0)
    {
        return WL_ERR_DATAGEN;
    }

    *graph_out = NULL;
    *first_room_out = NULL;
    *num_rooms_out = 0;

    dg_charstet_to_charset(dg_get_charset(), charset_out);

    Graph *graph = NULL;
    graph_create(room_graph_compare, (GraphDestroyFn)room_destroy, &graph);

    Room **rooms = NULL;

    while (has_more_rooms())
    {
        DG_Room dg_room = get_next_room();

        Room *room = room_create(dg_room.id, NULL, dg_room.width, dg_room.height);

        if (room == NULL)
        {
            stop_flow(rooms, graph);
            return NO_MEMORY;
        }
        bool *floor_grid_copy = NULL;

        if (dg_room.floor_grid != NULL)
        {
            floor_grid_copy = floor_grid_allocation(dg_room);
            if (floor_grid_copy == NULL)
            {
                room_destroy(room);
                stop_flow(rooms, graph);
                return NO_MEMORY;
            }
        }
        room_set_floor_grid(room, floor_grid_copy);

        if(datagen_set_portal(dg_room, room) == false){
            room_destroy(room);
            stop_flow(rooms, graph);
            return NO_MEMORY;
        }

        Treasure *treasures = NULL;
        if (dg_room.treasure_count > 0)
        {
            treasures = allocated_treasures(dg_room.treasures, dg_room.treasure_count);
        }
        room_set_treasures(room, treasures, dg_room.treasure_count);

        Pushable *pushables = NULL;
        if (dg_room.pushable_count > 0)
        {
            pushables = allocated_pushables(dg_room.pushables, dg_room.pushable_count);
        }
        /* set directly — room owns this array */
        room->pushables      = pushables;
        room->pushable_count = dg_room.pushable_count;

        if (*first_room_out == NULL)
        {
            *first_room_out = room;
        }

        graph_insert(graph, room);

        Room **tmp = realloc(rooms, sizeof(Room *) * (*num_rooms_out + 1));
        if (tmp == NULL)
        {
            stop_flow(rooms, graph);
            return NO_MEMORY;
        }
        rooms = tmp;
        rooms[*num_rooms_out] = room;
        (*num_rooms_out)++;
    }
    connect_rooms_via_portals(graph, rooms, *num_rooms_out);

    free(rooms);
    *graph_out = graph;
    stop_datagen();
    return OK;
}