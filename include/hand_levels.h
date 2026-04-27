#ifndef HAND_LEVELS_H
#define HAND_LEVELS_H

#include "game.h"

#include <tonc.h>

#define HAND_LEVEL_HAND_TYPE_COUNT ((int)FLUSH_FIVE + 1)

typedef enum PlanetType
{
    PLANET_PLUTO,
    PLANET_MERCURY,
    PLANET_URANUS,
    PLANET_VENUS,
    PLANET_SATURN,
    PLANET_JUPITER,
    PLANET_EARTH,
    PLANET_MARS,
    PLANET_NEPTUNE,
    PLANET_PLANET_X,
    PLANET_CERES,
    PLANET_ERIS,
    PLANET_MAX
} PlanetType;

typedef struct
{
    u32 base_chips;
    u32 base_mult;
    u32 chips_per_level;
    u32 mult_per_level;
    const char* display_name;
} HandLevelInfo;

typedef struct
{
    u8 level;
    u32 chips;
    u32 mult;
} HandRunState;

bool hand_level_hand_type_is_valid(enum HandType hand_type);
bool planet_type_is_valid(PlanetType planet);
void hand_levels_init_run(void);
void hand_level_upgrade(enum HandType hand_type);
bool hand_level_upgrade_for_planet(PlanetType planet);
const HandRunState* hand_level_get(enum HandType hand_type);
const HandLevelInfo* hand_level_get_info(enum HandType hand_type);
const char* hand_level_get_display_name(enum HandType hand_type);
const char* planet_get_display_name(PlanetType planet);
enum HandType hand_level_canonical_hand_type(enum HandType hand_type);
enum HandType planet_get_hand_type(PlanetType planet);

#endif // HAND_LEVELS_H
