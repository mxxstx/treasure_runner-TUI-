#include <check.h>
#include <stdlib.h>
#include "room.h"

static Room *r = NULL;

void setup_room(void)
{
    r = room_create(1, "starting room", 5, 5);
    ck_assert_ptr_nonnull(r);

    bool *floor_grid = malloc(sizeof(bool) * 25);
        for (int i = 0; i < 5; i++) {
            for (int j = 0; j < 5; j++) {
                int idx = i * 5 + j;
                floor_grid[idx] = true; // All walkable
                if (i == 0 || i == 4 || j == 0 || j == 4) {
                    floor_grid[idx] = false; // Boundary walls
                }
            }
        }
    ck_assert_int_eq(room_set_floor_grid(r, floor_grid), OK);

    Portal *portals = malloc(sizeof(Portal) * 1);
    portals[0].id = 1;
    portals[0].x = 4;
    portals[0].y = 0;
    portals[0].target_room_id = 2;
    portals[0].name = malloc(strlen("first portal room") + 1);
    strcpy(portals[0].name, "first portal room");


    ck_assert_int_eq(room_set_portals(r, portals, 1), OK);


    Treasure *treasures = malloc(sizeof(Treasure) * 1);
    treasures[0].id = 1;
    treasures[0].x = 4;
    treasures[0].y = 4;
    treasures[0].name = malloc(strlen("first treasure") + 1);
    strcpy(treasures[0].name, "first treasure");
    treasures[0].collected = false;   
    r->treasure_count = 1; 
    ck_assert_int_eq(room_set_treasures(r, treasures, 1), OK);

    Pushable *pushables = malloc(sizeof(Pushable) * 1);
    pushables[0].id = 1;
    pushables[0].x = 2;
    pushables[0].y = 2;
    pushables[0].initial_x = 2;
    pushables[0].initial_y = 2;
    pushables[0].name = malloc(strlen("first pushable") + 1);
    strcpy(pushables[0].name, "first pushable");
    r->pushable_count = 1;
    r->pushables = pushables;
}

void teardown_room(void)
{
    room_destroy(r);
    r = NULL;
}



START_TEST(test_room_create)
{
    ck_assert_ptr_nonnull(r);
    ck_assert_int_eq(r->id, 1);
    ck_assert_str_eq(r->name, "starting room");
    ck_assert_int_eq(r->width, 5);
    ck_assert_int_eq(r->height, 5);

}END_TEST

START_TEST(test_room_get_width)
{
    ck_assert_int_eq(room_get_width(r), 5);
    ck_assert_int_eq(room_get_width(NULL), 0);
}END_TEST

START_TEST(test_room_get_height)
{
    ck_assert_int_eq(room_get_height(r), 5);
    ck_assert_int_eq(room_get_height(NULL), 0);
}END_TEST

// START_TEST(test_room_get_treasure_count)
// {
//     ck_assert_int_eq(room_get_treasure_count(r),1);
//     ck_assert_int_eq(room_get_treasure_count(NULL),0);
// }


START_TEST(test_room_set_portals){
    Portal *new_portals = malloc(sizeof(Portal) * 2);
    new_portals[0].id=2;
    new_portals[0].x=0;
    new_portals[0].y=0;
    new_portals[0].target_room_id=3;
    new_portals[0].name = malloc(strlen("second portal") + 1);
    strcpy(new_portals[0].name, "second portal");

    new_portals[1].id=3;
    new_portals[1].x=1;
    new_portals[1].y=1;
    new_portals[1].target_room_id=1;
    new_portals[1].name = malloc(strlen("third portal") + 1);
    strcpy(new_portals[1].name, "third portal");

    ck_assert_int_eq(room_set_portals(r,new_portals,2),OK);
    ck_assert_int_eq(r->portal_count,2);
    ck_assert_str_eq(r->portals[0].name,"second portal");
    ck_assert_str_eq(r->portals[1].name,"third portal");
    ck_assert_int_eq(room_set_portals(r,NULL,2),INVALID_ARGUMENT);
    //try inserting x number of portals but portal count is x+1
}
END_TEST

START_TEST(test_room_set_treasures){
    Treasure *new_treasures = malloc(sizeof(Treasure) * 2);
    new_treasures[0].id=2;
    new_treasures[0].x=2;
    new_treasures[0].y=2;
    new_treasures[0].name = malloc(strlen("second treasure") + 1);
    strcpy(new_treasures[0].name, "second treasure");

    new_treasures[1].id=3;
    new_treasures[1].x=3;
    new_treasures[1].y=3;
    new_treasures[1].name = malloc(strlen("third treasure") + 1);
    strcpy(new_treasures[1].name, "third treasure");

    ck_assert_int_eq(room_set_treasures(r,new_treasures,2),OK);
    ck_assert_int_eq(r->treasure_count,2);
    ck_assert_str_eq(r->treasures[0].name,"second treasure");
    ck_assert_str_eq(r->treasures[1].name,"third treasure");

    ck_assert_int_eq(room_set_treasures(NULL,new_treasures,2),INVALID_ARGUMENT);
    ck_assert_int_eq(room_set_treasures(r,NULL,2),INVALID_ARGUMENT);
    //try inserting x number of treasures but treasure count is x+1
}
END_TEST

START_TEST(test_room_place_treasure){
    Treasure *new_treasure = malloc(sizeof(Treasure));
    new_treasure->id=4;
    new_treasure->x=1;
    new_treasure->y=1;
    new_treasure->name = malloc(strlen("fourth treasure") + 1);
    strcpy(new_treasure->name, "fourth treasure");
    ck_assert_int_eq(room_place_treasure(r,new_treasure),OK);
    ck_assert_int_eq(r->treasure_count,2);
    ck_assert_int_eq(room_place_treasure(NULL,new_treasure),INVALID_ARGUMENT);
    ck_assert_int_eq(room_place_treasure(r,NULL),INVALID_ARGUMENT);
}END_TEST

START_TEST(test_room_get_treasure_at){
    int treasure_id = room_get_treasure_at(r,4,4);
    ck_assert_int_eq(treasure_id,1);

    treasure_id = room_get_treasure_at(r,4,0);
    ck_assert_int_eq(treasure_id,-1);

    treasure_id = room_get_treasure_at(NULL,4,4);
    ck_assert_int_eq(treasure_id,-1);

    treasure_id = room_get_treasure_at(r,-1,4);
    ck_assert_int_eq(treasure_id,-1);

    treasure_id = room_get_treasure_at(r,4,-1);
    ck_assert_int_eq(treasure_id,-1);

    treasure_id = room_get_treasure_at(r,5,4);
    ck_assert_int_eq(treasure_id,-1);

    treasure_id = room_get_treasure_at(r,4,5);
    ck_assert_int_eq(treasure_id,-1);
}END_TEST

START_TEST(test_room_get_portal_destination){
    int dest_room_id = room_get_portal_destination(r,4,0);
    ck_assert_int_eq(dest_room_id,2);

    dest_room_id = room_get_portal_destination(r,4,4);
    ck_assert_int_eq(dest_room_id,-1);

    dest_room_id = room_get_portal_destination(NULL,4,0);
    ck_assert_int_eq(dest_room_id,-1);

    dest_room_id = room_get_portal_destination(r,-1,0);
    ck_assert_int_eq(dest_room_id,-1);

    dest_room_id = room_get_portal_destination(r,4,-1);
    ck_assert_int_eq(dest_room_id,-1);

    dest_room_id = room_get_portal_destination(r,5,0);
    ck_assert_int_eq(dest_room_id,-1);

    dest_room_id = room_get_portal_destination(r,4,5);
    ck_assert_int_eq(dest_room_id,-1);
}END_TEST

START_TEST(test_room_is_walkable){
    ck_assert_int_eq(room_is_walkable(r,0,0), false);
    ck_assert_int_eq(room_is_walkable(r,1,0), false);
    ck_assert_int_eq(room_is_walkable(r,1,1), true);  // interior
    ck_assert_int_eq(room_is_walkable(r,2,2), false); // pushable
    ck_assert_int_eq(room_is_walkable(r,4,4), false); // treasure
    ck_assert_int_eq(room_is_walkable(r,5,5), false); // out of bounds
    ck_assert_int_eq(room_is_walkable(NULL,0,0), false);
    ck_assert_int_eq(room_is_walkable(r,-1,0), false);
    ck_assert_int_eq(room_is_walkable(r,0,-1), false);

}END_TEST

START_TEST(test_room_classify_tile){
    int out_id;
    ck_assert_int_eq(room_classify_tile(r,4,4,&out_id),ROOM_TILE_TREASURE);
    ck_assert_int_eq(room_classify_tile(r,4,0,&out_id),ROOM_TILE_PORTAL);
    ck_assert_int_eq(room_classify_tile(r,0,0,&out_id),ROOM_TILE_WALL);
    ck_assert_int_eq(room_classify_tile(r,1,1,&out_id),ROOM_TILE_FLOOR);
}END_TEST

START_TEST(test_room_get_id){
    ck_assert_int_eq(room_get_id(r),1);
    ck_assert_int_eq(room_get_id(NULL),-1);

}END_TEST

START_TEST(test_room_pick_up_treasure){
    int treasure_id = room_get_treasure_at(r,4,4);
    ck_assert_int_eq(treasure_id,1);
    ck_assert_int_eq(room_pick_up_treasure(r,treasure_id,NULL),INVALID_ARGUMENT);
    ck_assert_int_eq(room_pick_up_treasure(NULL,treasure_id,NULL),INVALID_ARGUMENT);
    Treasure *t;
    ck_assert_int_eq(room_pick_up_treasure(r,treasure_id,&t),OK);
    ck_assert_ptr_nonnull(t);
    ck_assert_int_eq(t->id,1);
    treasure_id = room_get_treasure_at(r,4,4);
    ck_assert_int_eq(treasure_id,-1);
    ck_assert_int_eq(room_pick_up_treasure(NULL,1,NULL),INVALID_ARGUMENT);
}END_TEST

START_TEST(test_room_has_pushable_at){
    int *index_out = NULL;
     ck_assert_int_eq(room_has_pushable_at(r,0,0,index_out),false);
     ck_assert_int_eq(room_has_pushable_at(r,4,0,index_out),false);
     ck_assert_int_eq(room_has_pushable_at(r,4,4,index_out),false);
     ck_assert_int_eq(room_has_pushable_at(r,2,2,index_out),true);
}END_TEST

START_TEST(test_room_get_start_position){
    int x_out = 4;
    int y_out = 0;
    ck_assert_int_eq(room_get_start_position(r, &x_out, &y_out), OK);
    ck_assert_int_eq(x_out, 4);
    ck_assert_int_eq(y_out, 0);

    ck_assert_int_eq(room_get_start_position(NULL, &x_out, &y_out), INVALID_ARGUMENT);
    ck_assert_int_eq(room_get_start_position(r, NULL, &y_out), INVALID_ARGUMENT);
    ck_assert_int_eq(room_get_start_position(r, &x_out, NULL), INVALID_ARGUMENT);
}END_TEST



Suite *room_suite(void)
{
    Suite *s = suite_create("Room");

    TCase *tc_room = tcase_create("Room modification");
    TCase *tc_portal = tcase_create("Portal modification");
    TCase *tc_treasure = tcase_create("Treasure modification");
    TCase *tc_floor = tcase_create("Floor grid modification");
    TCase *tc_newImplementation = tcase_create("New implementation tests");
    tcase_add_checked_fixture(tc_room, setup_room, teardown_room);
    tcase_add_checked_fixture(tc_portal, setup_room, teardown_room);
    tcase_add_checked_fixture(tc_treasure, setup_room, teardown_room);
    tcase_add_checked_fixture(tc_floor, setup_room, teardown_room);
    tcase_add_checked_fixture(tc_newImplementation, setup_room, teardown_room);
    tcase_add_test(tc_room, test_room_create);
    tcase_add_test(tc_room, test_room_get_width);
    tcase_add_test(tc_room, test_room_get_height);
    tcase_add_test(tc_portal, test_room_set_portals);
    tcase_add_test(tc_treasure, test_room_set_treasures);
    tcase_add_test(tc_treasure, test_room_place_treasure);
    tcase_add_test(tc_treasure, test_room_get_treasure_at);
    tcase_add_test(tc_portal, test_room_get_portal_destination);
    tcase_add_test(tc_room, test_room_is_walkable);
    tcase_add_test(tc_room, test_room_classify_tile);
    tcase_add_test(tc_room, test_room_get_start_position);
    tcase_add_test(tc_newImplementation, test_room_get_id);
    tcase_add_test(tc_newImplementation, test_room_pick_up_treasure);
    tcase_add_test(tc_newImplementation, test_room_has_pushable_at);
    suite_add_tcase(s, tc_room);
    suite_add_tcase(s, tc_portal);
    suite_add_tcase(s, tc_treasure);
    suite_add_tcase(s, tc_floor);
    suite_add_tcase(s, tc_newImplementation);
    return s;
}