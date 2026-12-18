#include "blind.h"

#ifdef BLIND_HOST_TEST
#include "card.h"

#include <stddef.h>
#include <stdint.h>

#ifndef FIX_ONE
#define FIX_ONE 256
#endif

static inline FIXED fxmul(FIXED lhs, FIXED rhs)
{
    return (FIXED)(((int64_t)lhs * rhs) / FIX_ONE);
}

static inline int fx2int(FIXED value)
{
    return (int)(value / FIX_ONE);
}
#else
#include "blind_gfx.h"
#include "card.h"
#include "graphic_utils.h"
#include "list.h"
#include "stdbool.h"
#include "util.h"

#include <stdlib.h>
#include <tonc.h>
#endif

#ifndef BLIND_HOST_TEST
static const unsigned int* blind_gfxTiles[] = {
#define DEF_BLIND_GFX(idx) blind_gfx##idx##Tiles,
#include "../include/def_blind_gfx_table.h"
#undef DEF_BLIND_GFX
};

static const unsigned short* blind_gfxPal[] = {
#define DEF_BLIND_GFX(idx) blind_gfx##idx##Pal,
#include "../include/def_blind_gfx_table.h"
#undef DEF_BLIND_GFX
};
#endif

#ifndef BLIND_HOST_TEST
// Bitfields storing blinds we have yet to beat during the current run
static List unbeaten_boss_blinds;
static List unbeaten_showdown_blinds;
#endif

// Maps the ante number to the base blind requirement for that ante.
// The game starts at ante 1 which is at index 1 for base requirement 300.
// Ante 0 is also there in case it is ever reached.
static const u32 ante_lut[] = {100, 300, 800, 2000, 5000, 11000, 20000, 35000, 50000};

#define BLIND_NO_EFFECT           {BLIND_EFFECT_NONE, 0, 0}
#define BLIND_SCORE_MULT(mult)    {BLIND_EFFECT_SCORE_MULT, (mult), 0}
#define BLIND_DISABLE_DISCARDS    {BLIND_EFFECT_DISABLE_DISCARDS, 0, 0}
#define BLIND_ONE_HAND            {BLIND_EFFECT_ONE_HAND, 1, 0}
#define BLIND_DEBUFF_SUIT(suit)   {BLIND_EFFECT_DEBUFF_SUIT, (suit), 0}
#define BLIND_UNIQUE_HANDS        {BLIND_EFFECT_REQUIRE_UNIQUE_HANDS, 0, 0}
#define BLIND_SINGLE_HAND_TYPE    {BLIND_EFFECT_REQUIRE_SINGLE_HAND_TYPE, 0, 0}
#define BLIND_EXACT_CARDS(n)      {BLIND_EFFECT_EXACT_CARDS_PLAYED, (n), 0}

// clang-format off
static Blind _blind_type_map[BLIND_TYPE_MAX] = {
    {BLIND_TYPE_SMALL,   FIX_ONE,          3, BLIND_NO_EFFECT},
    {BLIND_TYPE_BIG,    (FIX_ONE * 3) / 2, 4, BLIND_NO_EFFECT},
    {BLIND_TYPE_HOOK,    FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_OX,      FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_HOUSE,   FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_WALL,    FIX_ONE * 2,      5, BLIND_SCORE_MULT(FIX_ONE * 2)},
    {BLIND_TYPE_WHEEL,   FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_ARM,     FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_CLUB,    FIX_ONE * 2,      5, BLIND_DEBUFF_SUIT(CLUBS)},
    {BLIND_TYPE_FISH,    FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_PSYCHIC, FIX_ONE * 2,      5, BLIND_EXACT_CARDS(5)},
    {BLIND_TYPE_GOAD,    FIX_ONE * 2,      5, BLIND_DEBUFF_SUIT(SPADES)},
    {BLIND_TYPE_WATER,   FIX_ONE * 2,      5, BLIND_DISABLE_DISCARDS},
    {BLIND_TYPE_WINDOW,  FIX_ONE * 2,      5, BLIND_DEBUFF_SUIT(DIAMONDS)},
    {BLIND_TYPE_MANACLE, FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_EYE,     FIX_ONE * 2,      5, BLIND_UNIQUE_HANDS},
    {BLIND_TYPE_MOUTH,   FIX_ONE * 2,      5, BLIND_SINGLE_HAND_TYPE},
    {BLIND_TYPE_PLANT,   FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_SERPENT, FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_PILLAR,  FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_NEEDLE,  FIX_ONE * 2,      5, BLIND_ONE_HAND},
    {BLIND_TYPE_HEAD,    FIX_ONE * 2,      5, BLIND_DEBUFF_SUIT(HEARTS)},
    {BLIND_TYPE_TOOTH,   FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_FLINT,   FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_MARK,    FIX_ONE * 2,      5, BLIND_NO_EFFECT},
    {BLIND_TYPE_ACORN,   FIX_ONE * 2,      8, BLIND_NO_EFFECT},
    {BLIND_TYPE_LEAF,    FIX_ONE * 2,      8, BLIND_NO_EFFECT},
    {BLIND_TYPE_VESSEL,  FIX_ONE * 2,      8, BLIND_SCORE_MULT(FIX_ONE * 3)},
    {BLIND_TYPE_HEART,   FIX_ONE * 2,      8, BLIND_NO_EFFECT},
    {BLIND_TYPE_BELL,    FIX_ONE * 2,      8, BLIND_NO_EFFECT}
};
// clang-format on

static const BlindEffect no_blind_effect = BLIND_NO_EFFECT;

static const char* blind_display_names[BLIND_TYPE_MAX] = {
    [BLIND_TYPE_SMALL] = "Small Blind",
    [BLIND_TYPE_BIG] = "Big Blind",
    [BLIND_TYPE_HOOK] = "The Hook",
    [BLIND_TYPE_OX] = "The Ox",
    [BLIND_TYPE_HOUSE] = "The House",
    [BLIND_TYPE_WALL] = "The Wall",
    [BLIND_TYPE_WHEEL] = "The Wheel",
    [BLIND_TYPE_ARM] = "The Arm",
    [BLIND_TYPE_CLUB] = "The Club",
    [BLIND_TYPE_FISH] = "The Fish",
    [BLIND_TYPE_PSYCHIC] = "The Psychic",
    [BLIND_TYPE_GOAD] = "The Goad",
    [BLIND_TYPE_WATER] = "The Water",
    [BLIND_TYPE_WINDOW] = "The Window",
    [BLIND_TYPE_MANACLE] = "The Manacle",
    [BLIND_TYPE_EYE] = "The Eye",
    [BLIND_TYPE_MOUTH] = "The Mouth",
    [BLIND_TYPE_PLANT] = "The Plant",
    [BLIND_TYPE_SERPENT] = "The Serpent",
    [BLIND_TYPE_PILLAR] = "The Pillar",
    [BLIND_TYPE_NEEDLE] = "The Needle",
    [BLIND_TYPE_HEAD] = "The Head",
    [BLIND_TYPE_TOOTH] = "The Tooth",
    [BLIND_TYPE_FLINT] = "The Flint",
    [BLIND_TYPE_MARK] = "The Mark",
    [BLIND_TYPE_ACORN] = "Amber Acorn",
    [BLIND_TYPE_LEAF] = "Verdant Leaf",
    [BLIND_TYPE_VESSEL] = "Violet Vessel",
    [BLIND_TYPE_HEART] = "Crimson Heart",
    [BLIND_TYPE_BELL] = "Cerulean Bell",
};

static const Blind* get_blind_data(enum BlindType type)
{
    if (type < 0 || type >= BLIND_TYPE_MAX)
    {
        return NULL;
    }

    return &_blind_type_map[type];
}

static bool blind_effect_has_kind(const BlindEffect* effect, BlindEffectKind kind)
{
    return effect != NULL && effect->kind == kind;
}

static FIXED blind_get_score_req_multiplier(const Blind* blind)
{
    FIXED multiplier = blind->score_req_multipler;

    if (blind_effect_has_kind(&blind->effect, BLIND_EFFECT_SCORE_MULT))
    {
        multiplier = fxmul(multiplier, blind->effect.param0);
    }

    return multiplier;
}

#ifndef BLIND_HOST_TEST
void blind_init()
{
    // Set up the palette used by normal blind tokens.
    // We will never need to edit it ever again.
    memcpy16(&pal_obj_bank[NORMAL_BLIND_PB], blind_gfxPal[0], NUM_ELEM_IN_ARR(blind_gfx0Pal));

    return;
}
#endif

u32 blind_get_requirement(enum BlindType type, int ante)
{
    const Blind* blind = get_blind_data(type);
    if (blind == NULL)
    {
        return 0;
    }

    // Ensure ante is within valid range
    if (ante < 0 || ante > MAX_ANTE)
        ante = 0;

    return fx2int(blind_get_score_req_multiplier(blind) * ante_lut[ante]);
}

int blind_get_reward(enum BlindType type)
{
    const Blind* blind = get_blind_data(type);
    return blind ? blind->reward : 0;
}

const char* blind_get_display_name(enum BlindType type)
{
    if (type < 0 || type >= BLIND_TYPE_MAX)
    {
        return NULL;
    }

    return blind_display_names[type];
}

const char* blind_get_effect_description(enum BlindType type)
{
    const Blind* blind = get_blind_data(type);
    const BlindEffect* effect = blind ? &blind->effect : &no_blind_effect;
    switch (effect->kind)
    {
        case BLIND_EFFECT_SCORE_MULT:
            return "Extra large score req";
        case BLIND_EFFECT_DISABLE_DISCARDS:
            return "No discards this round";
        case BLIND_EFFECT_ONE_HAND:
            return "Only 1 hand this round";
        case BLIND_EFFECT_DEBUFF_SUIT:
            switch (effect->param0)
            {
                case CLUBS:
                    return "All Club cards debuffed";
                case DIAMONDS:
                    return "All Diamond cards debuffed";
                case HEARTS:
                    return "All Heart cards debuffed";
                case SPADES:
                    return "All Spade cards debuffed";
                default:
                    return "Suit cards debuffed";
            }
        case BLIND_EFFECT_REQUIRE_UNIQUE_HANDS:
            return "No repeat hand types";
        case BLIND_EFFECT_REQUIRE_SINGLE_HAND_TYPE:
            return "Play one hand type only";
        case BLIND_EFFECT_EXACT_CARDS_PLAYED:
            return "Must play exactly 5 cards";
        case BLIND_EFFECT_NONE:
        default:
            return "Effect not implemented";
    }
}

const BlindEffect* blind_get_effect(enum BlindType type)
{
    const Blind* blind = get_blind_data(type);
    return blind ? &blind->effect : &no_blind_effect;
}

int blind_get_debuffed_suit(enum BlindType type)
{
    const BlindEffect* effect = blind_get_effect(type);

    if (!blind_effect_has_kind(effect, BLIND_EFFECT_DEBUFF_SUIT))
    {
        return UNDEFINED;
    }

    return effect->param0;
}

bool blind_card_is_debuffed(enum BlindType type, const Card* card)
{
    int debuffed_suit = blind_get_debuffed_suit(type);
    if (card == NULL || debuffed_suit == UNDEFINED)
    {
        return false;
    }

    // Suit debuffs use the same scoring-suit helper as flush/joker checks so Wild cards
    // consistently match every suit-based query.
    return card_has_suit_for_scoring(card, debuffed_suit);
}

int blind_get_hand_limit(enum BlindType type, int base_hands)
{
    const BlindEffect* effect = blind_get_effect(type);

    if (blind_effect_has_kind(effect, BLIND_EFFECT_ONE_HAND))
    {
        return effect->param0;
    }

    return base_hands;
}

int blind_get_discard_limit(enum BlindType type, int base_discards)
{
    const BlindEffect* effect = blind_get_effect(type);

    if (blind_effect_has_kind(effect, BLIND_EFFECT_DISABLE_DISCARDS))
    {
        return 0;
    }

    return base_discards;
}

int blind_get_exact_cards_required(enum BlindType type)
{
    const BlindEffect* effect = blind_get_effect(type);

    if (blind_effect_has_kind(effect, BLIND_EFFECT_EXACT_CARDS_PLAYED))
    {
        return effect->param0;
    }

    return 0;
}

bool blind_eye_allows(u16 played_mask, enum HandType hand_type)
{
    // The Eye: a hand type may be played at most once per round.
    if (hand_type == NONE)
    {
        return false;
    }
    return (played_mask & (u16)(1U << (unsigned)hand_type)) == 0;
}

bool blind_mouth_allows(enum HandType locked_hand_type, enum HandType hand_type)
{
    // The Mouth: the first played hand type locks the round to that type.
    if (hand_type == NONE)
    {
        return false;
    }
    if (locked_hand_type == NONE)
    {
        return true; // First play of the round locks the type in.
    }
    return locked_hand_type == hand_type;
}

bool blind_psychic_allows(enum BlindType type, int cards_to_play)
{
    int required = blind_get_exact_cards_required(type);
    if (required <= 0)
    {
        return true;
    }
    return cards_to_play == required;
}

bool blind_hand_type_is_allowed(
    enum BlindType type,
    enum HandType hand_type,
    u16 played_mask,
    enum HandType locked_hand_type
)
{
    const BlindEffect* effect = blind_get_effect(type);
    switch (effect->kind)
    {
        case BLIND_EFFECT_REQUIRE_UNIQUE_HANDS:
            return blind_eye_allows(played_mask, hand_type);
        case BLIND_EFFECT_REQUIRE_SINGLE_HAND_TYPE:
            return blind_mouth_allows(locked_hand_type, hand_type);
        default:
            return true;
    }
}

#ifndef BLIND_HOST_TEST
// Fills the unbeaten boss blinds lists
// This must be called at the beginning of a run
void init_unbeaten_blinds_list(bool showdown)
{
    // create the lists when calling for the first time
    static bool init = false;
    if (!init)
    {
        init = true;
        unbeaten_showdown_blinds = list_create();
        unbeaten_boss_blinds = list_create();
    }

    List* p_unbeaten_blinds = showdown ? &unbeaten_showdown_blinds : &unbeaten_boss_blinds;

    // empty the list just to be sure
    list_clear(p_unbeaten_blinds);

    int lower_blind = showdown ? BLIND_TYPE_SHOWDOWN : BLIND_TYPE_BOSS;
    int upper_blind = showdown ? BLIND_TYPE_MAX - 1 : BLIND_TYPE_SHOWDOWN - 1;

    for (int i = lower_blind; i <= upper_blind; i++)
    {
        list_push_back(p_unbeaten_blinds, &_blind_type_map[i]);
    }
}

enum BlindType roll_blind_type(bool showdown)
{
    List* p_unbeaten_blinds = showdown ? &unbeaten_showdown_blinds : &unbeaten_boss_blinds;

    // Fill the list with all blinds if it is empty
    // (happens on startup or if we have beaten all blinds)
    if (list_is_empty(p_unbeaten_blinds))
    {
        init_unbeaten_blinds_list(showdown);
    }

    // roll a random blind among the unbeaten ones
    int random_blind_idx = rand() % list_get_len(p_unbeaten_blinds);
    Blind* random_blind = list_get_at_idx(p_unbeaten_blinds, random_blind_idx);

    return random_blind->type;
}

void set_blind_beaten(enum BlindType type)
{
    bool showdown = (type >= BLIND_TYPE_SHOWDOWN);
    List* p_unbeaten_blinds = showdown ? &unbeaten_showdown_blinds : &unbeaten_boss_blinds;

    // find the beaten blind idx in the list
    int beaten_idx = 0;
    Blind* beaten_blind = NULL;
    ListItr itr = list_itr_create(p_unbeaten_blinds);

    while ((beaten_blind = list_itr_next(&itr)))
    {
        if (beaten_blind->type == type)
        {
            break;
        }
        beaten_idx++;
    }

    if (beaten_idx < list_get_len(p_unbeaten_blinds))
    {
        list_remove_at_idx(p_unbeaten_blinds, beaten_idx);
    }
}

static u32 get_blind_pb(enum BlindType type)
{
    return (type <= BLIND_TYPE_BIG) ? NORMAL_BLIND_PB : BOSS_BLIND_PB;
}

static u32 get_blind_spritesheet_idx(enum BlindType type)
{
    // See comment below in blind_get_color why we differenciate before/after the Mark
    return (type < BLIND_TYPE_MARK)
             ? type / BLIND_TOKENS_PER_SPRITESHEET
             : BLIND_TYPE_MARK / BLIND_TOKENS_PER_SPRITESHEET + type - BLIND_TYPE_MARK;
}

u16 blind_get_color(enum BlindType type, enum BlindColorIndex index)
{
    // Do a little translation of palette idx -> custom array idx
    // All blinds before the Mark are arranged in pairs with their palettte split in two
    // | XX |  1 |  2 |  3 |  4 |  5 |  6 |  7 | -> first sprite
    // | XX |  9 | 10 | 11 | 12 | 13 | 14 | 15 | -> second sprite
    // so we need to offset the color indices by 8 for blinds with an odd type
    // From the Mark onwards, all sprites are alone in their spritesheet, so no need to offset
    u32 color_idx = index + ((type < BLIND_TYPE_MARK)
                                 ? BLIND_TOKEN_PALETTE_SIZE * (type % BLIND_TOKENS_PER_SPRITESHEET)
                                 : 0);
    return blind_gfxPal[get_blind_spritesheet_idx(type)][color_idx];
}

void apply_blind_colors(enum BlindType type)
{
    // keep track of active boss blind spritesheet to copy colors only when changing
    static u32 active_boss_spritesheet = BLIND_TYPE_MAX;
    u32 new_spritesheet = get_blind_spritesheet_idx(type);

    // No need to update normal blind palette
    if (type < BLIND_TYPE_BOSS || active_boss_spritesheet == new_spritesheet)
    {
        return;
    }

    active_boss_spritesheet = new_spritesheet;

    // Just copy the palette as is to the sprite palette bank
    memcpy16(
        &pal_obj_bank[BOSS_BLIND_PB],
        blind_gfxPal[active_boss_spritesheet],
        NUM_ELEM_IN_ARR(blind_gfx0Pal)
    );
}

static u32 get_layer_tile_index(int layer)
{
    // All Blind sprites are stored sequentially and correspond to their IDs
    return (BLIND_BASE_LAYER + layer) * BLIND_SPRITE_OFFSET;
}

void apply_blind_tiles(enum BlindType type, int layer)
{
    u32 spritesheet_idx = get_blind_spritesheet_idx(type);
    u32 sprite_idx = (type < BLIND_TYPE_MARK) ? type % BLIND_TOKENS_PER_SPRITESHEET : 0;
    memcpy32(
        &tile_mem[TILE_MEM_OBJ_CHARBLOCK0_IDX][get_layer_tile_index(layer)],
        &blind_gfxTiles[spritesheet_idx][sprite_idx * BLIND_SPRITE_COPY_SIZE],
        BLIND_SPRITE_COPY_SIZE
    );

    apply_blind_colors(type);
}

Sprite* blind_token_new(enum BlindType type, int x, int y, int layer)
{
    apply_blind_tiles(type, layer);

    Sprite* sprite = sprite_new(
        ATTR0_SQUARE | ATTR0_4BPP,
        ATTR1_SIZE_32x32,
        get_layer_tile_index(layer),
        get_blind_pb(type),
        BLIND_BASE_LAYER + layer
    );
    sprite_position(sprite, x, y);

    return sprite;
}
#endif
