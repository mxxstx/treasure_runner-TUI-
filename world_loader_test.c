#include <check.h>
#include <stdlib.h>
#include "world_loader.h"

static  const char* config_file = "../assets/starter.ini";


START_TEST(test_world_loader_load_world)
{
    Graph* graph = NULL;
    Room* first_room = NULL;
    int num_rooms = 0;
    Charset charset;
    Status s = loader_load_world(config_file, &graph, &first_room, &num_rooms, &charset);
    ck_assert_int_eq(s, OK);
    ck_assert_ptr_nonnull(graph);
    ck_assert_ptr_nonnull(first_room);
    ck_assert_int_gt(num_rooms, 0);
    ck_assert_int_eq(charset.wall, '#');
    ck_assert_int_eq(charset.floor, '.');
    ck_assert_int_eq(charset.portal, 'X');
    ck_assert_int_eq(charset.treasure, '$');
    ck_assert_int_eq(charset.player, '@');

    // Clean up
    // Assuming graph_destroy is a function to free the graph
    // and room_destroy is a function to free the room
    // (Implement these functions as needed)
    // graph_destroy(graph); d
    // room_destroy(first_room);
}END_TEST

Suite *world_loader_suite(void)
{
    Suite *s = suite_create("World Loader");
    TCase *world_load  = tcase_create("World Loader Tests");
    tcase_add_test(world_load, test_world_loader_load_world);
    suite_add_tcase(s, world_load);
    return s;
}