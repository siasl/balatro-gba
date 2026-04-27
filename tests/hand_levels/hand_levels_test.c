#include <assert.h>
#include <stdbool.h>
#include <string.h>

#include "hand_levels.h"

typedef struct
{
    enum HandType hand_type;
    u8 level;
    u32 chips;
    u32 mult;
    const char* display_name;
} ExpectedHandState;

static const ExpectedHandState expected_initial_states[] = {
    {NONE,            0,   0,  0,  NULL},
    {HIGH_CARD,       1,   5,  1,  "Hi-Card"},
    {PAIR,            1,  10,  2,  "Pair"},
    {TWO_PAIR,        1,  20,  2,  "2 Pair"},
    {THREE_OF_A_KIND, 1,  30,  3,  "3 OAK"},
    {STRAIGHT,        1,  30,  4,  "Strt"},
    {FLUSH,           1,  35,  4,  "Flush"},
    {FULL_HOUSE,      1,  40,  4,  "Full H"},
    {FOUR_OF_A_KIND,  1,  60,  7,  "4 OAK"},
    {STRAIGHT_FLUSH,  1, 100,  8,  "Strt F"},
    {ROYAL_FLUSH,     1, 100,  8,  "Royal F"},
    {FIVE_OF_A_KIND,  1, 120, 12,  "5 OAK"},
    {FLUSH_HOUSE,     1, 140, 14,  "Flush H"},
    {FLUSH_FIVE,      1, 160, 16,  "Flush 5"},
};

static const enum HandType expected_planet_map[PLANET_MAX] = {
    HIGH_CARD,
    PAIR,
    TWO_PAIR,
    THREE_OF_A_KIND,
    STRAIGHT,
    FLUSH,
    FULL_HOUSE,
    FOUR_OF_A_KIND,
    STRAIGHT_FLUSH,
    FIVE_OF_A_KIND,
    FLUSH_HOUSE,
    FLUSH_FIVE,
};

static const char* expected_planet_names[PLANET_MAX] = {
    "Pluto",
    "Mercury",
    "Uranus",
    "Venus",
    "Saturn",
    "Jupiter",
    "Earth",
    "Mars",
    "Neptune",
    "Planet X",
    "Ceres",
    "Eris",
};

static void assert_hand_state(enum HandType hand_type, u8 level, u32 chips, u32 mult)
{
    const HandRunState* state = hand_level_get(hand_type);

    assert(state != NULL);
    assert(state->level == level);
    assert(state->chips == chips);
    assert(state->mult == mult);
}

static void test_hand_levels_init_run(void)
{
    hand_levels_init_run();

    for (int i = 0; i < HAND_LEVEL_HAND_TYPE_COUNT; i++)
    {
        const ExpectedHandState* expected = &expected_initial_states[i];
        const HandLevelInfo* info = hand_level_get_info(expected->hand_type);

        assert(hand_level_hand_type_is_valid(expected->hand_type));
        assert_hand_state(expected->hand_type, expected->level, expected->chips, expected->mult);
        assert(info->base_chips == expected->chips);
        assert(info->base_mult == expected->mult);

        const char* display_name = hand_level_get_display_name(expected->hand_type);

        if (expected->display_name == NULL)
        {
            assert(display_name == NULL);
        }
        else
        {
            assert(strcmp(display_name, expected->display_name) == 0);
        }
    }
}

static void test_hand_level_upgrade_only_changes_target_hand(void)
{
    hand_levels_init_run();

    hand_level_upgrade(PAIR);

    assert_hand_state(PAIR, 2, 25, 3);
    assert_hand_state(HIGH_CARD, 1, 5, 1);
    assert_hand_state(TWO_PAIR, 1, 20, 2);
}

static void test_royal_flush_uses_straight_flush_progression(void)
{
    const HandLevelInfo* straight_flush_info = hand_level_get_info(STRAIGHT_FLUSH);
    const HandLevelInfo* royal_flush_info = hand_level_get_info(ROYAL_FLUSH);

    hand_levels_init_run();

    assert(hand_level_canonical_hand_type(ROYAL_FLUSH) == STRAIGHT_FLUSH);
    assert(straight_flush_info->base_chips == royal_flush_info->base_chips);
    assert(straight_flush_info->base_mult == royal_flush_info->base_mult);
    assert(straight_flush_info->chips_per_level == royal_flush_info->chips_per_level);
    assert(straight_flush_info->mult_per_level == royal_flush_info->mult_per_level);
    assert(strcmp(hand_level_get_display_name(ROYAL_FLUSH), "Royal F") == 0);

    hand_level_upgrade(STRAIGHT_FLUSH);
    assert_hand_state(STRAIGHT_FLUSH, 2, 140, 12);
    assert_hand_state(ROYAL_FLUSH, 2, 140, 12);

    hand_level_upgrade(ROYAL_FLUSH);
    assert_hand_state(STRAIGHT_FLUSH, 3, 180, 16);
    assert_hand_state(ROYAL_FLUSH, 3, 180, 16);
}

static void test_planet_mapping_and_upgrade_helper(void)
{
    hand_levels_init_run();

    for (int i = 0; i < PLANET_MAX; i++)
    {
        PlanetType planet = (PlanetType)i;

        assert(planet_type_is_valid(planet));
        assert(planet_get_hand_type(planet) == expected_planet_map[i]);
        assert(strcmp(planet_get_display_name(planet), expected_planet_names[i]) == 0);
    }

    assert(hand_level_upgrade_for_planet(PLANET_JUPITER));
    assert_hand_state(FLUSH, 2, 50, 6);
}

static void test_invalid_inputs_fall_back_safely(void)
{
    hand_levels_init_run();

    assert(!hand_level_hand_type_is_valid((enum HandType)-1));
    assert(!hand_level_hand_type_is_valid((enum HandType)HAND_LEVEL_HAND_TYPE_COUNT));
    assert(!planet_type_is_valid((PlanetType)-1));
    assert(!planet_type_is_valid(PLANET_MAX));

    assert(hand_level_canonical_hand_type((enum HandType)-1) == NONE);
    assert(planet_get_hand_type((PlanetType)-1) == NONE);
    assert(planet_get_hand_type(PLANET_MAX) == NONE);
    assert(planet_get_display_name((PlanetType)-1) == NULL);
    assert(!hand_level_upgrade_for_planet((PlanetType)-1));
    assert(!hand_level_upgrade_for_planet(PLANET_MAX));

    assert_hand_state(NONE, 0, 0, 0);
    assert_hand_state(HIGH_CARD, 1, 5, 1);
}

int main(void)
{
    test_hand_levels_init_run();
    test_hand_level_upgrade_only_changes_target_hand();
    test_royal_flush_uses_straight_flush_progression();
    test_planet_mapping_and_upgrade_helper();
    test_invalid_inputs_fall_back_safely();
    return 0;
}
