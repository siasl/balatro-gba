#include "pack.h"

#include "bitset.h"

#include <stddef.h>

// Static pack info table. Prices/counts mirror Balatro's pack values.
static const PackInfo s_pack_infos[] = {
    {PACK_BUFFOON,   PACK_SIZE_NORMAL, 2, 1, 4},
    {PACK_BUFFOON,   PACK_SIZE_JUMBO,  4, 1, 6},
    {PACK_BUFFOON,   PACK_SIZE_MEGA,   4, 2, 8},
    {PACK_CELESTIAL, PACK_SIZE_NORMAL, 3, 1, 4},
    {PACK_CELESTIAL, PACK_SIZE_JUMBO,  5, 1, 6},
    {PACK_CELESTIAL, PACK_SIZE_MEGA,   5, 2, 8},
    {PACK_ARCANA,    PACK_SIZE_NORMAL, 3, 1, 4},
    {PACK_ARCANA,    PACK_SIZE_JUMBO,  5, 1, 6},
    {PACK_ARCANA,    PACK_SIZE_MEGA,   5, 2, 8},
    {PACK_STANDARD,  PACK_SIZE_NORMAL, 3, 1, 4},
    {PACK_STANDARD,  PACK_SIZE_JUMBO,  5, 1, 6},
    {PACK_STANDARD,  PACK_SIZE_MEGA,   5, 2, 8},
};

#define PACK_INFOS_COUNT ((int)(sizeof(s_pack_infos) / sizeof(s_pack_infos[0])))

static CardEnhancement pack_roll_standard_enhancement(PackRngFunc rng);
static CardEdition pack_roll_standard_edition(PackRngFunc rng);
static CardSeal pack_roll_standard_seal(PackRngFunc rng);

static const TarotInfo s_tarot_infos[TAROT_MAX] = {
    [TAROT_FOOL] = {
        TAROT_FOOL, "The Fool", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_MAGICIAN] = {
        TAROT_MAGICIAN, "The Magician", 0, 0, CARD_ENHANCEMENT_LUCKY, false, false
    },
    [TAROT_HIGH_PRIESTESS] = {
        TAROT_HIGH_PRIESTESS, "The High Priestess", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_EMPRESS] = {
        TAROT_EMPRESS, "The Empress", 1, 2, CARD_ENHANCEMENT_MULT, true, true
    },
    [TAROT_EMPEROR] = {
        TAROT_EMPEROR, "The Emperor", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_HIEROPHANT] = {
        TAROT_HIEROPHANT, "The Hierophant", 1, 2, CARD_ENHANCEMENT_BONUS, true, true
    },
    [TAROT_LOVERS] = {
        TAROT_LOVERS, "The Lovers", 1, 1, CARD_ENHANCEMENT_WILD, true, true
    },
    [TAROT_CHARIOT] = {
        TAROT_CHARIOT, "The Chariot", 1, 1, CARD_ENHANCEMENT_STEEL, true, true
    },
    [TAROT_JUSTICE] = {
        // Disabled until Glass break behavior has a clean model/scoring hook.
        TAROT_JUSTICE, "Justice", 1, 1, CARD_ENHANCEMENT_GLASS, false, false
    },
    [TAROT_HERMIT] = {
        TAROT_HERMIT, "The Hermit", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_WHEEL_OF_FORTUNE] = {
        TAROT_WHEEL_OF_FORTUNE, "The Wheel of Fortune", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_STRENGTH] = {
        TAROT_STRENGTH, "Strength", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_HANGED_MAN] = {
        TAROT_HANGED_MAN, "The Hanged Man", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_DEATH] = {
        TAROT_DEATH, "Death", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_TEMPERANCE] = {
        TAROT_TEMPERANCE, "Temperance", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_DEVIL] = {
        TAROT_DEVIL, "The Devil", 1, 1, CARD_ENHANCEMENT_GOLD, true, true
    },
    [TAROT_TOWER] = {
        TAROT_TOWER, "The Tower", 0, 0, CARD_ENHANCEMENT_STONE, false, false
    },
    [TAROT_STAR] = {
        TAROT_STAR, "The Star", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_MOON] = {
        TAROT_MOON, "The Moon", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_SUN] = {
        TAROT_SUN, "The Sun", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_JUDGEMENT] = {
        TAROT_JUDGEMENT, "Judgement", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
    [TAROT_WORLD] = {
        TAROT_WORLD, "The World", 0, 0, CARD_ENHANCEMENT_NONE, false, false
    },
};

const PackInfo* pack_get_info(PackType type, PackSize size)
{
    for (int i = 0; i < PACK_INFOS_COUNT; i++)
    {
        if (s_pack_infos[i].type == type && s_pack_infos[i].size == size)
        {
            return &s_pack_infos[i];
        }
    }
    return NULL;
}

const char* pack_get_display_name(PackType type, PackSize size)
{
    if (type == PACK_BUFFOON)
    {
        switch (size)
        {
            case PACK_SIZE_NORMAL: return "Buffoon Pack";
            case PACK_SIZE_JUMBO:  return "Jumbo Buffoon";
            case PACK_SIZE_MEGA:   return "Mega Buffoon";
            default: break;
        }
    }
    else if (type == PACK_CELESTIAL)
    {
        switch (size)
        {
            case PACK_SIZE_NORMAL: return "Celestial Pack";
            case PACK_SIZE_JUMBO:  return "Jumbo Celestial";
            case PACK_SIZE_MEGA:   return "Mega Celestial";
            default: break;
        }
    }
    else if (type == PACK_ARCANA)
    {
        switch (size)
        {
            case PACK_SIZE_NORMAL: return "Arcana Pack";
            case PACK_SIZE_JUMBO:  return "Jumbo Arcana";
            case PACK_SIZE_MEGA:   return "Mega Arcana";
            default: break;
        }
    }
    else if (type == PACK_STANDARD)
    {
        switch (size)
        {
            case PACK_SIZE_NORMAL: return "Standard Pack";
            case PACK_SIZE_JUMBO:  return "Jumbo Standard";
            case PACK_SIZE_MEGA:   return "Mega Standard";
            default: break;
        }
    }
    return "Pack";
}

int pack_pick_distinct_joker_ids(
    Bitset* available,
    int max_id,
    int count,
    int* out_ids,
    PackRngFunc rng
)
{
    if (available == NULL || out_ids == NULL || rng == NULL || count <= 0 || max_id <= 0)
    {
        return 0;
    }

    // Collect all available IDs into a working list, then sample without
    // replacement. This is a pure helper so it does not mutate `available`.
    int picked = 0;
    // Fixed cap matches MAX_DEFINABLE_JOKERS practical bound.
    int avail_ids[256];
    int avail_count = 0;
    for (int id = 0; id < max_id && avail_count < (int)(sizeof(avail_ids) / sizeof(avail_ids[0]));
         id++)
    {
        if (bitset_get_idx(available, id))
        {
            avail_ids[avail_count++] = id;
        }
    }

    while (picked < count && avail_count > 0)
    {
        int idx = rng() % avail_count;
        out_ids[picked++] = avail_ids[idx];
        // Swap-remove
        avail_ids[idx] = avail_ids[avail_count - 1];
        avail_count--;
    }

    return picked;
}

int pack_pick_distinct_planets(
    int count,
    PlanetType* out_planets,
    PackRngFunc rng
)
{
    if (out_planets == NULL || rng == NULL || count <= 0)
    {
        return 0;
    }

    PlanetType avail_planets[PLANET_MAX];
    int avail_count = 0;
    for (int i = 0; i < PLANET_MAX; i++)
    {
        avail_planets[avail_count++] = (PlanetType)i;
    }

    int picked = 0;
    while (picked < count && avail_count > 0)
    {
        int idx = rng() % avail_count;
        out_planets[picked++] = avail_planets[idx];
        avail_planets[idx] = avail_planets[avail_count - 1];
        avail_count--;
    }

    return picked;
}

int pack_pick_distinct_tarots(
    int count,
    TarotType* out_tarots,
    PackRngFunc rng
)
{
    if (out_tarots == NULL || rng == NULL || count <= 0)
    {
        return 0;
    }

    TarotType avail_tarots[TAROT_MAX];
    int avail_count = 0;
    for (int i = 0; i < TAROT_MAX; i++)
    {
        const TarotInfo* info = tarot_get_info((TarotType)i);
        if (info != NULL && info->enabled && info->can_use_in_pack)
        {
            avail_tarots[avail_count++] = (TarotType)i;
        }
    }

    int picked = 0;
    while (picked < count && avail_count > 0)
    {
        int idx = rng() % avail_count;
        out_tarots[picked++] = avail_tarots[idx];
        avail_tarots[idx] = avail_tarots[avail_count - 1];
        avail_count--;
    }

    return picked;
}

int pack_generate_standard_card_options(
    int count,
    PackStandardCard* out_cards,
    PackRngFunc rng
)
{
    if (out_cards == NULL || rng == NULL || count <= 0)
    {
        return 0;
    }

    if (count > PACK_STANDARD_MAX_OPTIONS)
    {
        count = PACK_STANDARD_MAX_OPTIONS;
    }

    for (int i = 0; i < count; i++)
    {
        // Duplicates are valid pack outcomes. Modifier rolls use base-game
        // Standard Pack rates; voucher multipliers can layer on later.
        out_cards[i].suit = (u8)(rng() % PACK_STANDARD_NUM_SUITS);
        out_cards[i].rank = (u8)(rng() % PACK_STANDARD_NUM_RANKS);
        out_cards[i].enhancement = pack_roll_standard_enhancement(rng);
        out_cards[i].edition = pack_roll_standard_edition(rng);
        out_cards[i].seal = pack_roll_standard_seal(rng);
    }

    return count;
}

static CardEnhancement pack_roll_standard_enhancement(PackRngFunc rng)
{
    if ((rng() % PACK_STANDARD_RATE_DENOMINATOR) >= PACK_STANDARD_ENHANCEMENT_RATE)
    {
        return CARD_ENHANCEMENT_NONE;
    }

    static const CardEnhancement enhancements[] = {
        CARD_ENHANCEMENT_BONUS,
        CARD_ENHANCEMENT_MULT,
        CARD_ENHANCEMENT_WILD,
        CARD_ENHANCEMENT_GLASS,
        CARD_ENHANCEMENT_STEEL,
        CARD_ENHANCEMENT_STONE,
        CARD_ENHANCEMENT_GOLD,
        CARD_ENHANCEMENT_LUCKY,
    };
    return enhancements[rng() % (int)(sizeof(enhancements) / sizeof(enhancements[0]))];
}

static CardEdition pack_roll_standard_edition(PackRngFunc rng)
{
    int roll = rng() % PACK_STANDARD_RATE_DENOMINATOR;
    if (roll < PACK_STANDARD_EDITION_POLYCHROME_RATE)
    {
        return CARD_EDITION_POLYCHROME;
    }
    if (roll < PACK_STANDARD_EDITION_POLYCHROME_RATE + PACK_STANDARD_EDITION_HOLOGRAPHIC_RATE)
    {
        return CARD_EDITION_HOLOGRAPHIC;
    }
    if (roll < PACK_STANDARD_EDITION_POLYCHROME_RATE + PACK_STANDARD_EDITION_HOLOGRAPHIC_RATE +
                   PACK_STANDARD_EDITION_FOIL_RATE)
    {
        return CARD_EDITION_FOIL;
    }
    return CARD_EDITION_NONE;
}

static CardSeal pack_roll_standard_seal(PackRngFunc rng)
{
    if ((rng() % PACK_STANDARD_RATE_DENOMINATOR) >= PACK_STANDARD_SEAL_RATE)
    {
        return CARD_SEAL_NONE;
    }

    static const CardSeal seals[] = {
        CARD_SEAL_GOLD,
        CARD_SEAL_RED,
        CARD_SEAL_BLUE,
        CARD_SEAL_PURPLE,
    };
    return seals[rng() % (int)(sizeof(seals) / sizeof(seals[0]))];
}

const TarotInfo* tarot_get_info(TarotType type)
{
    if (type < 0 || type >= TAROT_MAX)
    {
        return NULL;
    }
    return &s_tarot_infos[type];
}

const char* tarot_get_display_name(TarotType type)
{
    const TarotInfo* info = tarot_get_info(type);
    if (info == NULL)
    {
        return "Tarot";
    }
    return info->display_name;
}

bool tarot_validate_target_count(TarotType type, int target_count)
{
    const TarotInfo* info = tarot_get_info(type);
    if (info == NULL || !info->enabled)
    {
        return false;
    }
    return target_count >= info->min_targets && target_count <= info->max_targets;
}

CardEnhancement tarot_get_target_enhancement(TarotType type)
{
    const TarotInfo* info = tarot_get_info(type);
    if (info == NULL)
    {
        return CARD_ENHANCEMENT_NONE;
    }
    return info->target_enhancement;
}

const char* tarot_get_effect_description(TarotType type)
{
    switch (type)
    {
        case TAROT_EMPRESS:    return "1-2 -> Mult";
        case TAROT_HIEROPHANT: return "1-2 -> Bonus";
        case TAROT_LOVERS:     return "1 -> Wild";
        case TAROT_CHARIOT:    return "1 -> Steel";
        case TAROT_DEVIL:      return "1 -> Gold";
        default:               return "";
    }
}
