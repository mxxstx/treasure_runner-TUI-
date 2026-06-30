#include <check.h>
#include <stdlib.h>
#include "game_engine.h"

static GameEngine *engine = NULL;

void setup_game_engine(void)
{
    const char *config_path = "../assets/starter.ini";
    Status s = game_engine_create(config_path, &engine);
    ck_assert_int_eq(s, OK);
    ck_assert_ptr_nonnull(engine);
}

void teardown_game_engine(void)
{
    game_engine_destroy(engine);
    engine = NULL;
}

START_TEST(test_game_engine_get_player)
{
    const Player *player = game_engine_get_player(engine);
    ck_assert_ptr_nonnull(player);

}END_TEST

START_TEST(test_game_engine_move_player)
{
    ck_assert_int_eq(game_engine_move_player(engine, DIR_NORTH), OK);
    ck_assert_int_eq(game_engine_move_player(engine, DIR_SOUTH), OK);
    ck_assert_int_eq(game_engine_move_player(engine, DIR_EAST), ROOM_IMPASSABLE);
    ck_assert_int_eq(game_engine_move_player(engine, DIR_WEST), ROOM_IMPASSABLE);
    ck_assert_int_eq(game_engine_move_player(NULL, DIR_NORTH), INVALID_ARGUMENT);

}END_TEST

START_TEST(test_game_engine_get_room_count)
{
    int count = 0;
    ck_assert_int_eq(game_engine_get_room_count(engine, &count), OK);
    ck_assert_int_gt(count, 0);
    ck_assert_int_eq(game_engine_get_room_count(NULL, &count), INVALID_ARGUMENT);
    ck_assert_int_eq(game_engine_get_room_count(engine, NULL), NULL_POINTER); 
}END_TEST

START_TEST(test_game_engine_get_room_dimensions)
{
    int width = 0, height = 0;
    ck_assert_int_eq(game_engine_get_room_dimensions(engine, &width, &height), OK);
    ck_assert_int_gt(width, 0);
    ck_assert_int_gt(height, 0);
    ck_assert_int_eq(game_engine_get_room_dimensions(NULL, &width, &height), INVALID_ARGUMENT);
    ck_assert_int_eq(game_engine_get_room_dimensions(engine, NULL, &height), NULL_POINTER);
    ck_assert_int_eq(game_engine_get_room_dimensions(engine, &width, NULL), NULL_POINTER);
}END_TEST

START_TEST(test_game_engine_reset)
{
    ck_assert_int_eq(game_engine_reset(engine), OK);
    ck_assert_int_eq(game_engine_reset(NULL), INVALID_ARGUMENT);

}END_TEST

START_TEST(test_game_engine_render_current_room)
{
    char *room_str = NULL;
    ck_assert_int_eq(game_engine_render_current_room(engine, &room_str), OK);
    ck_assert_ptr_nonnull(room_str);
    free(room_str);
    ck_assert_int_eq(game_engine_render_current_room(NULL, &room_str), INVALID_ARGUMENT);
    ck_assert_int_eq(game_engine_render_current_room(engine, NULL), NULL_POINTER);
}END_TEST

START_TEST(test_game_engine_render_room)
{
    char *room_str = NULL;
    ck_assert_int_eq(game_engine_render_room(engine, 1, &room_str), OK);
    ck_assert_ptr_nonnull(room_str);
    free(room_str);
    ck_assert_int_eq(game_engine_render_room(NULL, 1, &room_str), INVALID_ARGUMENT);

}END_TEST

START_TEST(test_game_engine_get_room_ids)
{
    int *ids = NULL;
    int count = 0;
    ck_assert_int_eq(game_engine_get_room_ids(engine, &ids, &count), OK);
    ck_assert_ptr_nonnull(ids);
    ck_assert_int_gt(count, 0);
    free(ids);
    ck_assert_int_eq(game_engine_get_room_ids(NULL, &ids, &count), INVALID_ARGUMENT);
    ck_assert_int_eq(game_engine_get_room_ids(engine, NULL, &count), NULL_POINTER);
    ck_assert_int_eq(game_engine_get_room_ids(engine, &ids, NULL), NULL_POINTER);
}END_TEST
Suite *game_engine_suite(void)
{
    Suite *s = suite_create("Game Engine");
    TCase *game_engine_tests = tcase_create("Game Engine Tests");

    tcase_add_checked_fixture(game_engine_tests, setup_game_engine, teardown_game_engine);
    tcase_add_test(game_engine_tests, test_game_engine_get_player);
    tcase_add_test(game_engine_tests, test_game_engine_move_player);
    tcase_add_test(game_engine_tests, test_game_engine_get_room_count);
    tcase_add_test(game_engine_tests, test_game_engine_get_room_dimensions);
    tcase_add_test(game_engine_tests, test_game_engine_reset);
    tcase_add_test(game_engine_tests, test_game_engine_render_current_room);
    tcase_add_test(game_engine_tests, test_game_engine_render_room);
    tcase_add_test(game_engine_tests, test_game_engine_get_room_ids);

    suite_add_tcase(s, game_engine_tests);
    return s;
}