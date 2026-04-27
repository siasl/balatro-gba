#include "hand_levels.h"

#include <stddef.h>

#define HAND_LEVEL_INFO_STRAIGHT_FLUSH_VALUES(display_name_literal) \
    {                                                               \
        .base_chips = 100,                                          \
        .base_mult = 8,                                             \
        .chips_per_level = 40,                                      \
        .mult_per_level = 4,                                        \
        .display_name = display_name_literal                        \
    }

// Base values and level-up deltas match Balatro's Planet card hand upgrades.
static const HandLevelInfo hand_level_info[HAND_LEVEL_HAND_TYPE_COUNT] = {
    {.base_chips = 0,   .base_mult = 0,  .chips_per_level = 0,  .mult_per_level = 0, .display_name = NULL     }, // NONE
    {.base_chips = 5,   .base_mult = 1,  .chips_per_level = 10, .mult_per_level = 1, .display_name = "Hi-Card"}, // HIGH_CARD
    {.base_chips = 10,  .base_mult = 2,  .chips_per_level = 15, .mult_per_level = 1, .display_name = "Pair"   }, // PAIR
    {.base_chips = 20,  .base_mult = 2,  .chips_per_level = 20, .mult_per_level = 1, .display_name = "2 Pair" }, // TWO_PAIR
    {.base_chips = 30,  .base_mult = 3,  .chips_per_level = 20, .mult_per_level = 2, .display_name = "3 OAK"  }, // THREE_OF_A_KIND
    {.base_chips = 30,  .base_mult = 4,  .chips_per_level = 30, .mult_per_level = 3, .display_name = "Strt"   }, // STRAIGHT
    {.base_chips = 35,  .base_mult = 4,  .chips_per_level = 15, .mult_per_level = 2, .display_name = "Flush"  }, // FLUSH
    {.base_chips = 40,  .base_mult = 4,  .chips_per_level = 25, .mult_per_level = 2, .display_name = "Full H" }, // FULL_HOUSE
    {.base_chips = 60,  .base_mult = 7,  .chips_per_level = 30, .mult_per_level = 3, .display_name = "4 OAK"  }, // FOUR_OF_A_KIND
    HAND_LEVEL_INFO_STRAIGHT_FLUSH_VALUES("Strt F"),                                                                    // STRAIGHT_FLUSH
    HAND_LEVEL_INFO_STRAIGHT_FLUSH_VALUES("Royal F"),                                                                   // ROYAL_FLUSH
    {.base_chips = 120, .base_mult = 12, .chips_per_level = 35, .mult_per_level = 3, .display_name = "5 OAK"  }, // FIVE_OF_A_KIND
    {.base_chips = 140, .base_mult = 14, .chips_per_level = 40, .mult_per_level = 4, .display_name = "Flush H"}, // FLUSH_HOUSE
    {.base_chips = 160, .base_mult = 16, .chips_per_level = 50, .mult_per_level = 3, .display_name = "Flush 5"}  // FLUSH_FIVE
};

static HandRunState hand_run_state[HAND_LEVEL_HAND_TYPE_COUNT];

static const enum HandType planet_hand_types[PLANET_MAX] = {
    HIGH_CARD,       // PLANET_PLUTO
    PAIR,            // PLANET_MERCURY
    TWO_PAIR,        // PLANET_URANUS
    THREE_OF_A_KIND, // PLANET_VENUS
    STRAIGHT,        // PLANET_SATURN
    FLUSH,           // PLANET_JUPITER
    FULL_HOUSE,      // PLANET_EARTH
    FOUR_OF_A_KIND,  // PLANET_MARS
    STRAIGHT_FLUSH,  // PLANET_NEPTUNE
    FIVE_OF_A_KIND,  // PLANET_PLANET_X
    FLUSH_HOUSE,     // PLANET_CERES
    FLUSH_FIVE       // PLANET_ERIS
};

static const char* planet_display_names[PLANET_MAX] = {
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
    "Eris"
};

bool hand_level_hand_type_is_valid(enum HandType hand_type)
{
    return hand_type >= NONE && hand_type < HAND_LEVEL_HAND_TYPE_COUNT;
}

bool planet_type_is_valid(PlanetType planet)
{
    return planet >= PLANET_PLUTO && planet < PLANET_MAX;
}

static void hand_level_sync_royal_flush_run_state(void)
{
    hand_run_state[ROYAL_FLUSH] = hand_run_state[STRAIGHT_FLUSH];
}

static void hand_level_reset_hand_run_state(enum HandType hand_type)
{
    hand_run_state[hand_type].level = (hand_type == NONE) ? 0 : 1;
    hand_run_state[hand_type].chips = hand_level_info[hand_type].base_chips;
    hand_run_state[hand_type].mult  = hand_level_info[hand_type].base_mult;
}

enum HandType hand_level_canonical_hand_type(enum HandType hand_type)
{
    if (hand_type == ROYAL_FLUSH)
    {
        // Balatro upgrades Royal Flush through the Straight Flush planet path.
        return STRAIGHT_FLUSH;
    }

    return hand_level_hand_type_is_valid(hand_type) ? hand_type : NONE;
}

void hand_levels_init_run(void)
{
    for (int i = 0; i < HAND_LEVEL_HAND_TYPE_COUNT; i++)
    {
        hand_level_reset_hand_run_state((enum HandType)i);
    }

    hand_level_sync_royal_flush_run_state();
}

void hand_level_upgrade(enum HandType hand_type)
{
    enum HandType canonical_hand_type = hand_level_canonical_hand_type(hand_type);

    if (canonical_hand_type == NONE)
    {
        return;
    }

    const HandLevelInfo* info      = &hand_level_info[canonical_hand_type];
    HandRunState* run_state        = &hand_run_state[canonical_hand_type];
    run_state->level              += 1;
    run_state->chips              += info->chips_per_level;
    run_state->mult               += info->mult_per_level;
    hand_level_sync_royal_flush_run_state();
}

bool hand_level_upgrade_for_planet(PlanetType planet)
{
    enum HandType hand_type = planet_get_hand_type(planet);

    if (hand_type == NONE)
    {
        return false;
    }

    hand_level_upgrade(hand_type);
    return true;
}

const HandRunState* hand_level_get(enum HandType hand_type)
{
    enum HandType canonical_hand_type = hand_level_canonical_hand_type(hand_type);
    return &hand_run_state[canonical_hand_type];
}

const HandLevelInfo* hand_level_get_info(enum HandType hand_type)
{
    enum HandType valid_hand_type = hand_level_hand_type_is_valid(hand_type) ? hand_type : NONE;
    return &hand_level_info[valid_hand_type];
}

const char* hand_level_get_display_name(enum HandType hand_type)
{
    if (!hand_level_hand_type_is_valid(hand_type))
    {
        return NULL;
    }

    return hand_level_info[hand_type].display_name;
}

const char* planet_get_display_name(PlanetType planet)
{
    if (!planet_type_is_valid(planet))
    {
        return NULL;
    }

    return planet_display_names[planet];
}

enum HandType planet_get_hand_type(PlanetType planet)
{
    if (!planet_type_is_valid(planet))
    {
        return NONE;
    }

    return planet_hand_types[planet];
}
