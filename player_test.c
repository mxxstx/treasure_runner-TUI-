#include <check.h>
#include <stdlib.h>
#include "player.h"

static Player *p;

/* ---------- Setup / Teardown ---------- */

void setup_player(void)
{
    Status s = player_create(1, 1, 1, &p);
    ck_assert_int_eq(s, OK);
}

void teardown_player(void)
{
    player_destroy(p);
    p = NULL;
}

START_TEST(test_player_create_destroy)
{
    Player *local_p = NULL;
    ck_assert_int_eq(player_create(2, 3, 4, &local_p), OK);
    ck_assert_ptr_nonnull(local_p);
    ck_assert_int_eq(local_p->room_id, 2);
    ck_assert_int_eq(local_p->x, 3);
    ck_assert_int_eq(local_p->y, 4);
    player_destroy(local_p);

}
END_TEST

START_TEST(test_player_get_room)
{
    int room_id = player_get_room(p);
    ck_assert_int_eq(room_id, 1);
    ck_assert_int_eq(player_get_room(NULL), -1);
}
END_TEST

START_TEST(test_player_get_position)
{
    int x, y;
    ck_assert_int_eq(player_get_position(p, &x, &y), OK);
    ck_assert_int_eq(x, 1);
    ck_assert_int_eq(y, 1);

    ck_assert_int_eq(player_get_position(NULL, &x, &y), INVALID_ARGUMENT);
    ck_assert_int_eq(player_get_position(p, NULL, &y), INVALID_ARGUMENT);
    ck_assert_int_eq(player_get_position(p, &x, NULL), INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_set_position)
{
    ck_assert_int_eq(player_set_position(p, 6, 7), OK);
    ck_assert_int_eq(p->x, 6);
    ck_assert_int_eq(p->y, 7);

    ck_assert_int_eq(player_set_position(NULL, 6, 7), INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_move_to_room)
{
    ck_assert_int_eq(player_move_to_room(p, 10), OK);
    ck_assert_int_eq(p->room_id, 10);
    ck_assert_int_eq(player_move_to_room(NULL, 10), INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_reset_to_start)
{
    ck_assert_int_eq(player_set_position(p, 5, 5), OK);
    ck_assert_int_eq(player_move_to_room(p, 20), OK);
    ck_assert_int_eq(player_reset_to_start(p, 1, 2, 3), OK);
    ck_assert_int_eq(p->room_id, 1);
    ck_assert_int_eq(p->x, 2);
    ck_assert_int_eq(p->y, 3);

    ck_assert_int_eq(player_reset_to_start(NULL, 1, 2, 3), INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_try_collect)
{
    Treasure t;
    t.id = 42;
    t.x = 2;
    t.y = 3;
    t.name = "unaname 1";
    t.collected = false;
     ck_assert_int_eq(t.collected, false);
    ck_assert_int_eq(player_try_collect(p, &t), OK);
    ck_assert_int_eq(p->collected_count, 1);
    ck_assert_ptr_eq(p->collected_treasures[0], &t);
    ck_assert_int_eq(t.collected, true);

    // Try collecting the same treasure again
    ck_assert_int_eq(player_try_collect(p, &t), INVALID_ARGUMENT);

    // Try collecting a NULL treasure
    ck_assert_int_eq(player_try_collect(p, NULL), NULL_POINTER);

    // Try collecting with a NULL player
    ck_assert_int_eq(player_try_collect(NULL, &t), NULL_POINTER);
}
END_TEST

START_TEST(test_player_has_collected_treasure)
{
    Treasure t;
    t.id = 42;
    t.x = 2;
    t.y = 3;
    t.name = "unaname 1";
    t.collected = false;

    // Initially, the player has not collected the treasure
    ck_assert_int_eq(player_has_collected_treasure(p, 42), false);

    // Collect the treasure
    ck_assert_int_eq(player_try_collect(p, &t), OK);

    // Now the player should have collected the treasure
    ck_assert_int_eq(player_has_collected_treasure(p, 42), true);

    // Check with an invalid treasure ID
    ck_assert_int_eq(player_has_collected_treasure(p, -1), false);

    // Check with a NULL player
    ck_assert_int_eq(player_has_collected_treasure(NULL, 42), false);
}
END_TEST

START_TEST(test_player_get_collected_count)
{
    Treasure t1;
    t1.id = 42;
    t1.x = 2;
    t1.y = 3;
    t1.name = "unaname 1";
    t1.collected = false;

    Treasure t2;
    t2.id = 43;
    t2.x = 4;
    t2.y = 5;
    t2.name = "unaname 2";
    t2.collected = false;

    // Initially, the player has collected no treasures
    ck_assert_int_eq(player_get_collected_count(p), 0);

    // Collect the first treasure
    ck_assert_int_eq(player_try_collect(p, &t1), OK);
    ck_assert_int_eq(player_get_collected_count(p), 1);

    // Collect the second treasure
    ck_assert_int_eq(player_try_collect(p, &t2), OK);
    ck_assert_int_eq(player_get_collected_count(p), 2);

    // Check with a NULL player
    ck_assert_int_eq(player_get_collected_count(NULL), 0);
}
END_TEST

Suite *player_suite(void)
{
    //ds
    // Create a new test suite with a descriptive name d
    Suite *s = suite_create("Player");
    // Create a test case to group related tests
    TCase *tc_treasure_collection = tcase_create("Treasure Collection");
    TCase *tc_lifecycle = tcase_create("Lifecycle");
    TCase *tc_position = tcase_create("Position and Room State");
    TCase *tc_reset = tcase_create("Reset");
        // Attach setup and teardown functions to run before/after each test
    // setup_player() runs before each test to create a fresh player
    tcase_add_checked_fixture(tc_lifecycle, setup_player, teardown_player);
    tcase_add_checked_fixture(tc_position, setup_player, teardown_player);
    tcase_add_checked_fixture(tc_reset, setup_player, teardown_player);
    tcase_add_checked_fixture(tc_treasure_collection, setup_player, teardown_player);
    // // Add individual test functions to the test case
    tcase_add_test(tc_lifecycle, test_player_create_destroy);
    tcase_add_test(tc_position, test_player_get_room);
    tcase_add_test(tc_position, test_player_get_position);
    tcase_add_test(tc_position, test_player_set_position);
    tcase_add_test(tc_position, test_player_move_to_room);
    tcase_add_test(tc_reset, test_player_reset_to_start);
    tcase_add_test(tc_treasure_collection, test_player_try_collect);
    tcase_add_test(tc_treasure_collection, test_player_has_collected_treasure);
    tcase_add_test(tc_treasure_collection, test_player_get_collected_count);



    suite_add_tcase(s, tc_lifecycle);
    suite_add_tcase(s, tc_position);
    suite_add_tcase(s, tc_reset);
    suite_add_tcase(s, tc_treasure_collection);

    return s;

}