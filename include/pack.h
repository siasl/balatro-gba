/**
 * @file pack.h
 *
 * @brief Booster pack data model.
 *
 * Buffoon and Celestial Packs are wired into the shop/pack-open flow.
 * Arcana pack metadata and Tarot option data exist as pure model helpers.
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
#include "card.h"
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

typedef enum CardEnhancement
{
    CARD_ENHANCEMENT_NONE,
    CARD_ENHANCEMENT_BONUS,
    CARD_ENHANCEMENT_MULT,
    CARD_ENHANCEMENT_WILD,
    CARD_ENHANCEMENT_GLASS,
    CARD_ENHANCEMENT_STEEL,
    CARD_ENHANCEMENT_STONE,
    CARD_ENHANCEMENT_GOLD,
    CARD_ENHANCEMENT_LUCKY,
} CardEnhancement;
#endif

struct JokerObject;
typedef struct JokerObject JokerObject;

typedef enum PackType
{
    PACK_BUFFOON,
    PACK_CELESTIAL,
    PACK_ARCANA,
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

typedef enum TarotType
{
    TAROT_FOOL,
    TAROT_MAGICIAN,
    TAROT_HIGH_PRIESTESS,
    TAROT_EMPRESS,
    TAROT_EMPEROR,
    TAROT_HIEROPHANT,
    TAROT_LOVERS,
    TAROT_CHARIOT,
    TAROT_JUSTICE,
    TAROT_HERMIT,
    TAROT_WHEEL_OF_FORTUNE,
    TAROT_STRENGTH,
    TAROT_HANGED_MAN,
    TAROT_DEATH,
    TAROT_TEMPERANCE,
    TAROT_DEVIL,
    TAROT_TOWER,
    TAROT_STAR,
    TAROT_MOON,
    TAROT_SUN,
    TAROT_JUDGEMENT,
    TAROT_WORLD,
    TAROT_MAX
} TarotType;

typedef struct TarotInfo
{
    TarotType type;
    const char* display_name;
    u8 min_targets;
    u8 max_targets;
    CardEnhancement target_enhancement;
    bool enabled;
    bool can_use_in_pack;
} TarotInfo;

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
        TarotType tarot;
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

/**
 * @brief Pure helper: pick `count` distinct Tarot cards that are enabled and
 * pack-usable, writing them to `out_tarots`.
 *
 * @param count       Number of distinct Tarot cards to pick.
 * @param out_tarots  Destination array of size at least `count`.
 * @param rng         Pointer to a function returning a non-negative int. Lets
 *                    tests inject deterministic randomness.
 * @return Number of Tarot cards actually written. May be less than `count` if
 *         fewer enabled pack-usable Tarot cards exist.
 */
int pack_pick_distinct_tarots(
    int count,
    TarotType* out_tarots,
    PackRngFunc rng
);

/**
 * @brief Look up static Tarot metadata.
 */
const TarotInfo* tarot_get_info(TarotType type);

/**
 * @brief Get a Tarot display name.
 */
const char* tarot_get_display_name(TarotType type);

/**
 * @brief Validate whether a target count satisfies a Tarot's target range.
 */
bool tarot_validate_target_count(TarotType type, int target_count);

/**
 * @brief Get the enhancement applied by an enhancement Tarot.
 */
CardEnhancement tarot_get_target_enhancement(TarotType type);

/**
 * @brief Get a short description of the effect a Tarot applies.
 */
const char* tarot_get_effect_description(TarotType type);

#endif // PACK_H
