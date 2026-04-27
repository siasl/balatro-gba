/**
 * @file pack.h
 *
 * @brief Booster pack data model.
 *
 * Buffoon and Celestial Packs are wired into the shop/pack-open flow.
 * Other pack families remain reserved for later slices.
 */
#ifndef PACK_H
#define PACK_H

#ifdef PACK_HOST_TEST
#include <stdbool.h>
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
#else
#include <tonc.h>
#endif

#ifndef PACK_HOST_TEST
#include "hand_levels.h"
#else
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
#endif

struct JokerObject;
typedef struct JokerObject JokerObject;

typedef enum PackType
{
    PACK_BUFFOON,
    PACK_CELESTIAL,
    PACK_ARCANA,     // reserved, not implemented
    PACK_SPECTRAL,   // reserved, not implemented
    PACK_STANDARD,   // reserved, not implemented
    PACK_TYPE_MAX
} PackType;

typedef enum PackSize
{
    PACK_SIZE_NORMAL,
    PACK_SIZE_JUMBO,
    PACK_SIZE_MEGA,
    PACK_SIZE_MAX
} PackSize;

typedef struct PackInfo
{
    PackType type;
    PackSize size;
    u8 options_count;
    u8 picks_allowed;
    u8 price;
} PackInfo;

typedef enum PackOptionType
{
    PACK_OPTION_NONE,
    PACK_OPTION_JOKER,
    PACK_OPTION_PLANET,
    PACK_OPTION_TAROT,         // reserved, not implemented
    PACK_OPTION_SPECTRAL,      // reserved, not implemented
    PACK_OPTION_PLAYING_CARD,  // reserved, not implemented
} PackOptionType;

typedef struct PackOption
{
    PackOptionType type;
    union
    {
        JokerObject* joker;
        PlanetType planet;
        int tarot_id;
        int spectral_id;
        // CardObject* card; // reserved
    };
} PackOption;

/**
 * @brief Look up the static PackInfo for a given pack type and size.
 *
 * Only PACK_BUFFOON has all sizes implemented in the current pass. Other types
 * may return NULL for sizes that have not been authored yet.
 *
 * @param type Pack type.
 * @param size Pack size.
 * @return Pointer to a static PackInfo, or NULL if not defined.
 */
const PackInfo* pack_get_info(PackType type, PackSize size);

/**
 * @brief Get the display name of a pack.
 */
const char* pack_get_display_name(PackType type, PackSize size);

/**
 * @brief Pure helper: pick `count` distinct joker IDs from `available`, writing
 * them to `out_ids`. Does not mutate `available`. Uses `rng()` for randomness.
 *
 * @param available  Bitset of available joker IDs.
 * @param max_id     Upper bound on joker IDs to consider (exclusive).
 * @param count      Number of distinct IDs to pick.
 * @param out_ids    Destination array of size at least `count`.
 * @param rng        Pointer to a function returning a non-negative int. Lets
 *                   tests inject deterministic randomness.
 * @return Number of IDs actually written. May be less than `count` if not
 *         enough IDs were available.
 */
typedef int (*PackRngFunc)(void);
struct Bitset;
int pack_pick_distinct_joker_ids(
    struct Bitset* available,
    int max_id,
    int count,
    int* out_ids,
    PackRngFunc rng
);

/**
 * @brief Pure helper: pick `count` distinct Planet cards, writing them to
 * `out_planets`. Uses `rng()` for randomness and never mutates global state.
 *
 * @param count        Number of distinct planets to pick.
 * @param out_planets  Destination array of size at least `count`.
 * @param rng          Pointer to a function returning a non-negative int. Lets
 *                     tests inject deterministic randomness.
 * @return Number of Planets actually written. May be less than `count` if
 *         `count` exceeds PLANET_MAX.
 */
int pack_pick_distinct_planets(
    int count,
    PlanetType* out_planets,
    PackRngFunc rng
);

#endif // PACK_H
