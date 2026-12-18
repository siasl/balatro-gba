#include "joker.h"

#include "card.h"
#include "graphic_utils.h"
#include "joker_gfx.h"
#include "pool.h"
#include "soundbank.h"
#include "util.h"

// Generated from pack preview PNGs; used only for pack preview sprites in the shop.
#include "bufoon_pack.h"
#include "celestial_pack.h"
#include "planet_cards.h"
#include "vouchers.h"
#include "standard_pack.h"
#include "tarot_cards.h"
#include "tarot_pack.h"

#include <maxmod.h>
#include <stdlib.h>
#include <string.h>
#include <tonc.h>

#define JOKER_SCORE_TEXT_Y     48
#define HELD_CARD_SCORE_TEXT_Y 108
#define MAX_CARD_SCORE_STR_LEN 2
// what it was before (MAX_DEFINEABLE_JOKERS / JOKERS_PER_SPRITESHEET)
#define MAX_NUM_JOKERS_SPRITESHEETS 75
// Palette-bank slots reserved for pack preview sprites (one per pack family).
// Must be within [0, MAX_NUM_JOKERS_SPRITESHEETS) so they fit in joker_spritesheet_pb_map.
// Slots 0-17 are used by the 18 regular joker spritesheets.
#define CELESTIAL_PACK_SPRITESHEET_IDX 18
#define BUFFOON_PACK_SPRITESHEET_IDX   19
#define PLANET_CARDS_SPRITESHEET_IDX   20
#define TAROT_PACK_SPRITESHEET_IDX     21
#define TAROT_CARDS_SPRITESHEET_IDX    22
#define STANDARD_PACK_SPRITESHEET_IDX  23
#define VOUCHER_SPRITESHEET_IDX        24

static const unsigned int* joker_gfxTiles[] = {
#define DEF_JOKER_GFX(idx) joker_gfx##idx##Tiles,
#include "../include/def_joker_gfx_table.h"
#undef DEF_JOKER_GFX
};
static const unsigned short* joker_gfxPal[] = {
#define DEF_JOKER_GFX(idx) joker_gfx##idx##Pal,
#include "def_joker_gfx_table.h"
#undef DEF_JOKER_GFX
};

const static u8 edition_price_lut[MAX_EDITIONS] = {
    0, // BASE_EDITION
    2, // FOIL_EDITION
    3, // HOLO_EDITION
    5, // POLY_EDITION
    5, // NEGATIVE_EDITION
};

typedef struct
{
    const char* name;
    const char* effect_line_1;
    const char* effect_line_2;
} JokerHelpText;

static const JokerHelpText joker_help_text[] = {
    {"Joker",          "+4 Mult",                    ""                         },
    {"Abstract",       "+3 Mult per Joker",          "you have"                 },
    {"Half Joker",     "+20 Mult if hand",           "has 3 or fewer cards"     },
    {"Misprint",       "Random +0 to +23",           "Mult"                     },
    {"Scary Face",     "Scored face cards",          "give +30 Chips"           },
    {"Sock Buskin",    "Retrigger all",              "played face cards"        },
    {"Acrobat",        "x3 Mult on final",           "hand of round"            },
    {"Fibonacci",      "A,2,3,5,8 give",             "+8 Mult when scored"      },
    {"Scholar",        "Scored Aces give",           "+20 Chips +4 Mult"        },
    {"Crafty",         "+80 Chips if hand",          "contains a Flush"         },
    {"Droll",          "+10 Mult if hand",           "contains a Flush"         },
    {"Raised Fist",    "Lowest held card",           "adds 2x value Mult"       },
    {"Reserved Park",  "Held face cards",            "50% chance give $1"       },
    {"Business Card",  "Scored face cards",          "50% chance give $2"       },
    {"Hanging Chad",   "Retrigger first",            "played card 2 times"      },
    {"Joker Stencil",  "x1 Mult per empty",          "Joker slot"               },
    {"Banner",         "+30 Chips per",              "remaining discard"        },
    {"Shoot Moon",     "Held Queens each",           "give +13 Mult"            },
    {"Greedy Joker",   "Scored Diamonds",            "give +3 Mult"             },
    {"Lusty Joker",    "Scored Hearts",              "give +3 Mult"             },
    {"Wrathful Joker", "Scored Spades",              "give +3 Mult"             },
    {"Gluttonous",     "Scored Clubs",               "give +3 Mult"             },
    {"Crazy Joker",    "+12 Mult if hand",           "contains a Straight"      },
    {"Mad Joker",      "+10 Mult if hand",           "contains Two Pair"        },
    {"Clever Joker",   "+80 Chips if hand",          "contains Two Pair"        },
    {"Devious Joker",  "+100 Chips if hand",         "contains a Straight"      },
    {"Even Steven",    "Scored even cards",          "give +4 Mult"             },
    {"Blackboard",     "x3 Mult if held",            "cards are black suits"    },
    {"Mystic Summit",  "+15 Mult when",              "no discards remain"       },
    {"Walkie Talkie",  "Scored 10s and 4s",          "give +10 Chips +4 Mult"   },
    {"Zany Joker",     "+12 Mult if hand",           "contains 3 of a Kind"     },
    {"Wily Joker",     "+100 Chips if hand",         "contains 3 of a Kind"     },
    {"Sly Joker",      "+50 Chips if hand",          "contains a Pair"          },
    {"Jolly Joker",    "+8 Mult if hand",            "contains a Pair"          },
    {"Blue Joker",     "+2 Chips for each",          "card left in deck"        },
    {"Odd Todd",       "Scored odd cards",           "give +31 Chips"           },
    {"The Duo",        "x2 Mult if hand",            "contains a Pair"          },
    {"The Trio",       "x3 Mult if hand",            "contains 3 of a Kind"     },
    {"The Order",      "x3 Mult if hand",            "contains a Straight"      },
    {"The Tribe",      "x2 Mult if hand",            "contains a Flush"         },
    {"The Family",     "x4 Mult if hand",            "contains 4 of a Kind"     },
    {"Brainstorm",     "Copies leftmost",            "Joker ability"            },
    {"Smiley Face",    "Scored face cards",          "give +5 Mult"             },
    {"Bull",           "+2 Chips for",               "each $1 you have"         },
    {"Photograph",     "First scored face",          "card gives x2 Mult"       },
    {"Hack",           "Retrigger each",             "scored 2,3,4,5"           },
    {"Pareidolia",     "All cards count",            "as face cards"            },
    {"Bootstraps",     "+2 Mult for each",           "$5 you have"              },
    {"Shortcut",       "Straights can skip",         "one rank gap"             },
    {"Dusk",           "Retrigger played",           "cards on final hand"      },
    {"Four Fingers",   "Flushes/Straights",          "need only 4 cards"        },
    {"Seltzer",        "Retrigger all cards",        "for 10 hands"             },
    {"Blueprint",      "Copies Joker to",            "the right"                },
};

/* So for the card objects, I needed them to be properly sorted
   which is why they let you specify the layer index when creating a new card object.
   Since the cards would overlap a lot in your hand, If they weren't sorted properly, it would look
   like a mess. The joker objects are functionally identical to card objects, so they use the same
   logic. But I'm going to use a simpler approach for the joker objects since I'm lazy and sorting
   them wouldn't look good enough to warrant the effort.
*/
static bool used_layers[MAX_JOKER_OBJECTS] = {false}; // Track used layers for joker sprites
// TODO: Refactor sorting into SpriteObject?

// Maps the spritesheet index to the palette bank index allocated to it.
// Spritesheets that were not allocated are
static int joker_spritesheet_pb_map[MAX_NUM_JOKERS_SPRITESHEETS];
static int joker_pb_num_sprite_users[JOKER_LAST_PB - JOKER_BASE_PB + 1] = {0};

// See linked issue for context of maps
// https://github.com/GBALATRO/balatro-gba/issues/274#issue-3685075538

// clang-format off
// Map of Joker ID -> Spritesheet idx
static int joker_id_to_sprite_map[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1,
    2, 2,
    3, 3, 3, 3, 3,
    4, 4, 4, 4, 4,
    5, 5, 5, 5,
    6, 6, 6, 6,
    7, 7,
    8, 8,
    9,
    10,
    11,
    12,
    13,
    14,
    15,
    16,
    17,
};

// Map of Spritesheet idx -> first Joker ID in sheet
// This is used to determine the sprite index of a Joker's sprite
// within its spritesheet by substracting its ID to this starting ID.
// Notice how spritesheets with only one Joker have sequential starting IDs.
static int spritesheet_idx_to_starting_joker_id[] = {
     0, 18, 20, 22, 27, 32, 36, 40, 42, 44,
    45, 46, 47, 48, 49, 50, 51, 52
};
// clang-format on

static int s_get_num_spritesheets(void);
static int s_joker_get_spritesheet_idx(u8 joker_id);
static int s_joker_get_sprite_idx_in_sheet(u8 joker_id, int spritesheet_idx);
static void s_joker_pb_add_sprite_user(int pb);
static void s_joker_pb_remove_sprite_user(int pb);
static int s_joker_pb_get_num_sprite_users(int joker_pb);
static int s_get_unused_joker_pb(void);
static int s_allocate_pb_if_needed(u8 joker_id);
static JokerObject* joker_object_new_art_card(
    const unsigned int* tiles,
    const unsigned short* pal,
    int spritesheet_idx,
    int tile_offset
);

void joker_init()
{
    // This should init once only so no need to free
    int num_spritesheets = s_get_num_spritesheets();

    for (int i = 0; i < num_spritesheets; i++)
    {
        joker_spritesheet_pb_map[i] = UNDEFINED;
    }
}

Joker* joker_new(u8 id)
{
    if (id >= get_joker_registry_size())
        return NULL;

    Joker* joker = POOL_GET(Joker);
    const JokerInfo* jinfo = get_joker_registry_entry(id);

    joker->id = id;
    joker->modifier = BASE_EDITION; // TODO: Make this a parameter
    joker->value = jinfo->base_value + edition_price_lut[joker->modifier];
    joker->rarity = jinfo->rarity;
    joker->scoring_state = 0;
    joker->persistent_state = 0;

    // initialize persistent Joker data if needed
    JokerEffect* joker_effect = NULL;
    jinfo->joker_effect_func(joker, NULL, JOKER_EVENT_ON_JOKER_CREATED, &joker_effect);

    return joker;
}

void joker_destroy(Joker** joker)
{
    POOL_FREE(Joker, *joker);
    *joker = NULL;
}

u32 joker_get_score_effect(
    Joker* joker,
    Card* scored_card,
    enum JokerEvent joker_event,
    JokerEffect** joker_effect
)
{
    if (joker == NULL)
        return JOKER_EFFECT_FLAG_NONE;

    const JokerInfo* jinfo = get_joker_registry_entry(joker->id);
    if (!jinfo)
        return JOKER_EFFECT_FLAG_NONE;

    return jinfo->joker_effect_func(joker, scored_card, joker_event, joker_effect);
}

int joker_get_sell_value(const Joker* joker)
{
    if (joker == NULL)
    {
        return UNDEFINED;
    }

    return joker->value / 2;
}

const char* joker_get_display_name(int joker_id)
{
    if (joker_id < 0 || joker_id >= (int)NUM_ELEM_IN_ARR(joker_help_text))
    {
        return "Joker";
    }

    return joker_help_text[joker_id].name;
}

const char* joker_get_effect_line_1(int joker_id)
{
    if (joker_id < 0 || joker_id >= (int)NUM_ELEM_IN_ARR(joker_help_text))
    {
        return "No info yet";
    }

    return joker_help_text[joker_id].effect_line_1;
}

const char* joker_get_effect_line_2(int joker_id)
{
    if (joker_id < 0 || joker_id >= (int)NUM_ELEM_IN_ARR(joker_help_text))
    {
        return "";
    }

    return joker_help_text[joker_id].effect_line_2;
}

const char* joker_get_rarity_name(int rarity)
{
    switch (rarity)
    {
        case COMMON_JOKER:
            return "Common";
        case UNCOMMON_JOKER:
            return "Uncommon";
        case RARE_JOKER:
            return "Rare";
        case LEGENDARY_JOKER:
            return "Legendary";
        default:
            return "Unknown";
    }
}

// JokerObject methods
JokerObject* joker_object_new(Joker* joker)
{
    JokerObject* joker_object = POOL_GET(JokerObject);

    int layer = 0;
    for (int i = 0; i < MAX_JOKER_OBJECTS; i++)
    {
        if (!used_layers[i])
        {
            layer = i;
            used_layers[i] = true; // Mark this layer as used
            break;
        }
    }

    joker_object->joker = joker;
    joker_object->sprite_object = sprite_object_new();

    int tile_index = JOKER_TID + layer * JOKER_SPRITE_OFFSET;

    int joker_spritesheet_idx = s_joker_get_spritesheet_idx(joker->id);
    int joker_idx = s_joker_get_sprite_idx_in_sheet(joker->id, joker_spritesheet_idx);
    int joker_pb = s_allocate_pb_if_needed(joker->id);
    s_joker_pb_add_sprite_user(joker_pb);

    memcpy32(
        &tile_mem[TILE_MEM_OBJ_CHARBLOCK0_IDX][tile_index],
        &joker_gfxTiles[joker_spritesheet_idx][joker_idx * TILE_SIZE * JOKER_SPRITE_OFFSET],
        TILE_SIZE * JOKER_SPRITE_OFFSET
    );

    sprite_object_set_sprite(
        joker_object->sprite_object,
        sprite_new(
            ATTR0_SQUARE | ATTR0_4BPP | ATTR0_AFF,
            ATTR1_SIZE_32,
            tile_index,
            joker_pb,
            JOKER_STARTING_LAYER + layer
        )
    );

    return joker_object;
}

JokerObject* joker_object_new_pack_preview(PackType type)
{
    JokerObject* joker_object = POOL_GET(JokerObject);
    if (joker_object == NULL)
        return NULL;

    int layer = 0;
    for (int i = 0; i < MAX_JOKER_OBJECTS; i++)
    {
        if (!used_layers[i])
        {
            layer = i;
            used_layers[i] = true;
            break;
        }
    }

    // joker is NULL: this sprite has no Joker backing it.
    joker_object->joker = NULL;
    joker_object->sprite_object = sprite_object_new();

    int tile_index = JOKER_TID + layer * JOKER_SPRITE_OFFSET;

    // Select tile/palette data and spritesheet-map slot based on pack type.
    const unsigned int* tiles;
    const unsigned short* pal;
    int spritesheet_idx;

    if (type == PACK_CELESTIAL)
    {
        tiles = celestial_packTiles;
        pal   = celestial_packPal;
        spritesheet_idx = CELESTIAL_PACK_SPRITESHEET_IDX;
    }
    else if (type == PACK_ARCANA)
    {
        tiles = tarot_packTiles;
        pal   = tarot_packPal;
        spritesheet_idx = TAROT_PACK_SPRITESHEET_IDX;
    }
    else if (type == PACK_STANDARD)
    {
        tiles = standard_packTiles;
        pal   = standard_packPal;
        spritesheet_idx = STANDARD_PACK_SPRITESHEET_IDX;
    }
    else
    {
        // Default: Buffoon pack art for any remaining pack type.
        tiles = bufoon_packTiles;
        pal   = bufoon_packPal;
        spritesheet_idx = BUFFOON_PACK_SPRITESHEET_IDX;
    }

    // Re-use or allocate a palette bank, tracked in the shared spritesheet->pb map.
    int pb = joker_spritesheet_pb_map[spritesheet_idx];
    if (pb == UNDEFINED)
    {
        pb = s_get_unused_joker_pb();
        if (pb == UNDEFINED)
            pb = JOKER_BASE_PB;
        else
        {
            joker_spritesheet_pb_map[spritesheet_idx] = pb;
            memcpy16(&pal_obj_mem[PAL_ROW_LEN * pb], pal, PAL_ROW_LEN);
        }
    }
    s_joker_pb_add_sprite_user(pb);

    memcpy32(
        &tile_mem[TILE_MEM_OBJ_CHARBLOCK0_IDX][tile_index],
        tiles,
        TILE_SIZE * JOKER_SPRITE_OFFSET
    );

    sprite_object_set_sprite(
        joker_object->sprite_object,
        sprite_new(
            ATTR0_SQUARE | ATTR0_4BPP | ATTR0_AFF,
            ATTR1_SIZE_32,
            tile_index,
            pb,
            JOKER_STARTING_LAYER + layer
        )
    );

    return joker_object;
}

JokerObject* joker_object_new_planet_card(PlanetType planet)
{
    if (!planet_type_is_valid(planet))
    {
        return NULL;
    }

    return joker_object_new_art_card(
        planet_cardsTiles,
        planet_cardsPal,
        PLANET_CARDS_SPRITESHEET_IDX,
        planet
    );
}

JokerObject* joker_object_new_tarot_card(TarotType tarot)
{
    if (tarot < TAROT_FOOL || tarot >= TAROT_MAX)
    {
        return NULL;
    }

    return joker_object_new_art_card(
        tarot_cardsTiles,
        tarot_cardsPal,
        TAROT_CARDS_SPRITESHEET_IDX,
        tarot
    );
}

JokerObject* joker_object_new_voucher_card(VoucherType voucher)
{
    const VoucherInfo* info = voucher_get_info(voucher);
    if (info == NULL)
    {
        return NULL;
    }

    return joker_object_new_art_card(
        vouchersTiles,
        vouchersPal,
        VOUCHER_SPRITESHEET_IDX,
        info->gfx_index
    );
}

static JokerObject* joker_object_new_art_card(
    const unsigned int* tiles,
    const unsigned short* pal,
    int spritesheet_idx,
    int tile_offset
)
{
    JokerObject* joker_object = POOL_GET(JokerObject);
    if (joker_object == NULL)
        return NULL;

    int layer = 0;
    for (int i = 0; i < MAX_JOKER_OBJECTS; i++)
    {
        if (!used_layers[i])
        {
            layer = i;
            used_layers[i] = true;
            break;
        }
    }

    joker_object->joker = NULL;
    joker_object->sprite_object = sprite_object_new();

    int tile_index = JOKER_TID + layer * JOKER_SPRITE_OFFSET;
    int pb = joker_spritesheet_pb_map[spritesheet_idx];
    if (pb == UNDEFINED)
    {
        pb = s_get_unused_joker_pb();
        if (pb == UNDEFINED)
            pb = JOKER_BASE_PB;
        else
        {
            joker_spritesheet_pb_map[spritesheet_idx] = pb;
            memcpy16(&pal_obj_mem[PAL_ROW_LEN * pb], pal, PAL_ROW_LEN);
        }
    }
    s_joker_pb_add_sprite_user(pb);

    memcpy32(
        &tile_mem[TILE_MEM_OBJ_CHARBLOCK0_IDX][tile_index],
        &tiles[tile_offset * TILE_SIZE * JOKER_SPRITE_OFFSET],
        TILE_SIZE * JOKER_SPRITE_OFFSET
    );

    sprite_object_set_sprite(
        joker_object->sprite_object,
        sprite_new(
            ATTR0_SQUARE | ATTR0_4BPP | ATTR0_AFF,
            ATTR1_SIZE_32,
            tile_index,
            pb,
            JOKER_STARTING_LAYER + layer
        )
    );

    return joker_object;
}

void joker_object_destroy(JokerObject** joker_object)
{
    if (joker_object == NULL || *joker_object == NULL)
        return;

    int layer = sprite_get_layer(joker_object_get_sprite(*joker_object)) - JOKER_STARTING_LAYER;
    used_layers[layer] = false;

    int pb = sprite_get_pb(joker_object_get_sprite(*joker_object));
    s_joker_pb_remove_sprite_user(pb);
    if (s_joker_pb_get_num_sprite_users(pb) == 0)
    {
        if ((*joker_object)->joker != NULL)
        {
            joker_spritesheet_pb_map[s_joker_get_spritesheet_idx((*joker_object)->joker->id)] =
                UNDEFINED;
        }
        else
        {
            // Pack preview sprite (joker == NULL): scan non-joker spritesheet
            // slots to find which one owns this palette bank and clear it.
            for (int s = CELESTIAL_PACK_SPRITESHEET_IDX; s < MAX_NUM_JOKERS_SPRITESHEETS; s++)
            {
                if (joker_spritesheet_pb_map[s] == pb)
                {
                    joker_spritesheet_pb_map[s] = UNDEFINED;
                    break;
                }
            }
        }
    }

    sprite_object_destroy(&(*joker_object)->sprite_object); // Destroy the sprite
    joker_destroy(&(*joker_object)->joker);                 // Destroy the joker (safe for NULL)
    POOL_FREE(JokerObject, *joker_object);
    *joker_object = NULL;
}

void joker_object_update(JokerObject* joker_object)
{
    CardObject* card_object = (CardObject*)joker_object;
    card_object_update(card_object);
}

void joker_object_shake(JokerObject* joker_object, mm_word sound_id)
{
    sprite_object_shake(joker_object->sprite_object, sound_id);
}

void set_and_shift_text(char* str, int* cursor_pos_x, int* cursor_pos_y, int color_pb)
{
    tte_set_pos(*cursor_pos_x, *cursor_pos_y);
    tte_set_special(color_pb * TTE_SPECIAL_PB_MULT_OFFSET);
    tte_write(str);

    // + 1 For space
    const int joker_score_display_offset_px = (MAX_CARD_SCORE_STR_LEN + 1) * TTE_CHAR_SIZE;
    *cursor_pos_x += joker_score_display_offset_px;
}

bool joker_object_score(
    JokerObject* joker_object,
    CardObject* card_object,
    enum JokerEvent joker_event
)
{
    if (joker_object == NULL)
    {
        return false;
    }

    Card* scored_card = (card_object != NULL) ? card_object->card : NULL;
    JokerEffect* joker_effect = NULL;
    u32 effect_flags_ret =
        joker_get_score_effect(joker_object->joker, scored_card, joker_event, &joker_effect);

    if (effect_flags_ret == JOKER_EFFECT_FLAG_NONE)
    {
        return false;
    }

    u32 chips = get_chips();
    u32 mult = get_mult();
    int money = get_money();

    if (effect_flags_ret & JOKER_EFFECT_FLAG_RETRIGGER)
    {
        set_retrigger(joker_effect->retrigger);
    }

    // joker_effect.message will have been set if the Joker had anything custom to say

    int cursorPosX = TILE_SIZE; // Offset of one tile to better center the text on the card
    int cursorPosY = 0;
    if (joker_event == JOKER_EVENT_ON_CARD_HELD && card_object != NULL)
    {
        // display the text on top of the card instead of below the Joker for Held Cards effects
        cursorPosX += fx2int(card_object->sprite_object->x);
        cursorPosY = HELD_CARD_SCORE_TEXT_Y;
    }
    else
    {
        cursorPosX += fx2int(joker_object->sprite_object->x);
        cursorPosY = JOKER_SCORE_TEXT_Y;
    }

    mm_word sfx_id = UNDEFINED;
    if (effect_flags_ret & JOKER_EFFECT_FLAG_CHIPS)
    {
        chips = u32_protected_add(chips, joker_effect->chips);
        char score_buffer[INT_MAX_DIGITS + 2]; // For '+' and null terminator
        snprintf(score_buffer, sizeof(score_buffer), "+%lu", joker_effect->chips);
        set_and_shift_text(score_buffer, &cursorPosX, &cursorPosY, TTE_BLUE_PB);
        sfx_id = SFX_CHIPS_GENERIC; // The joker chips effect is "generic"
    }
    if (effect_flags_ret & JOKER_EFFECT_FLAG_MULT)
    {
        mult = u32_protected_add(mult, joker_effect->mult);
        char score_buffer[INT_MAX_DIGITS + 2];
        snprintf(score_buffer, sizeof(score_buffer), "+%lu", joker_effect->mult);
        set_and_shift_text(score_buffer, &cursorPosX, &cursorPosY, TTE_RED_PB);
        sfx_id = SFX_MULT;
    }
    // if xmult is zero, DO NOT multiply by it
    if (effect_flags_ret & JOKER_EFFECT_FLAG_XMULT && joker_effect->xmult > 0)
    {
        mult = u32_protected_mult(mult, joker_effect->xmult);
        char score_buffer[INT_MAX_DIGITS + 2];
        snprintf(score_buffer, sizeof(score_buffer), "X%lu", joker_effect->xmult);
        set_and_shift_text(score_buffer, &cursorPosX, &cursorPosY, TTE_RED_PB);
        sfx_id = SFX_XMULT;
    }
    if (effect_flags_ret & JOKER_EFFECT_FLAG_MONEY)
    {
        money += joker_effect->money;
        char score_buffer[INT_MAX_DIGITS + 2];
        snprintf(score_buffer, sizeof(score_buffer), "%d$", joker_effect->money);
        set_and_shift_text(score_buffer, &cursorPosX, &cursorPosY, TTE_YELLOW_PB);
        // TODO: Money sound effect
    }
    // custom message for Jokers (including retriggers where Jokers will say "Again!")
    // joker_effect->message will have been set if the Joker had anything custom to say
    if (effect_flags_ret & JOKER_EFFECT_FLAG_MESSAGE)
    {
        set_and_shift_text(joker_effect->message, &cursorPosX, &cursorPosY, TTE_WHITE_PB);
    }
    // this will start the Joker expire animation
    if (effect_flags_ret & JOKER_EFFECT_FLAG_EXPIRE && joker_effect->expire)
    {
        joker_object_shake(joker_object, UNDEFINED);
        list_push_back(get_expired_jokers_list(), joker_object);
    }

    // Update values
    set_chips(chips);
    set_mult(mult);
    set_money(money);

    // Update displays
    display_chips();
    display_mult();
    display_money();

    joker_object_shake(joker_object, sfx_id);

    return true;
}

Sprite* joker_object_get_sprite(JokerObject* joker_object)
{
    if (joker_object == NULL)
        return NULL;
    return sprite_object_get_sprite(joker_object->sprite_object);
}

int joker_get_random_rarity()
{
    int joker_rarity = 0;
    int rarity_roll = random() % 100;
    if (rarity_roll < COMMON_JOKER_CHANCE)
    {
        joker_rarity = COMMON_JOKER;
    }
    else if (rarity_roll < COMMON_JOKER_CHANCE + UNCOMMON_JOKER_CHANCE)
    {
        joker_rarity = UNCOMMON_JOKER;
    }
    else if (rarity_roll < COMMON_JOKER_CHANCE + UNCOMMON_JOKER_CHANCE + RARE_JOKER_CHANCE)
    {
        joker_rarity = RARE_JOKER;
    }
    else if (rarity_roll < COMMON_JOKER_CHANCE + UNCOMMON_JOKER_CHANCE + RARE_JOKER_CHANCE +
                               LEGENDARY_JOKER_CHANCE)
    {
        joker_rarity = LEGENDARY_JOKER;
    }

    return joker_rarity;
}

static int s_get_num_spritesheets()
{
    return MAX_NUM_JOKERS_SPRITESHEETS;
}

static int s_joker_get_spritesheet_idx(u8 joker_id)
{
    return joker_id_to_sprite_map[joker_id];
}

static int s_joker_get_sprite_idx_in_sheet(u8 joker_id, int spritesheet_idx)
{
    return joker_id - spritesheet_idx_to_starting_joker_id[joker_id_to_sprite_map[joker_id]];
}

static void s_joker_pb_add_sprite_user(int pb)
{
    joker_pb_num_sprite_users[pb - JOKER_BASE_PB]++;
}

static void s_joker_pb_remove_sprite_user(int pb)
{
    int num_sprite_users = joker_pb_num_sprite_users[pb - JOKER_BASE_PB];
    joker_pb_num_sprite_users[pb - JOKER_BASE_PB] = max(0, num_sprite_users - 1);
}

static int s_joker_pb_get_num_sprite_users(int joker_pb)
{
    return joker_pb_num_sprite_users[joker_pb - JOKER_BASE_PB];
}

static int s_get_unused_joker_pb()
{
    for (int i = 0; i < NUM_ELEM_IN_ARR(joker_pb_num_sprite_users); i++)
    {
        if (joker_pb_num_sprite_users[i] == 0)
        {
            return (i + JOKER_BASE_PB);
        }
    }

    return UNDEFINED;
}

static int s_allocate_pb_if_needed(u8 joker_id)
{
    int joker_spritesheet_idx = s_joker_get_spritesheet_idx(joker_id);
    int joker_pb = joker_spritesheet_pb_map[joker_spritesheet_idx];
    if (joker_pb != UNDEFINED)
    {
        // Already allocated
        return joker_pb;
    }

    // Allocate a new palette
    joker_pb = s_get_unused_joker_pb();

    if (joker_pb == UNDEFINED)
    {
        // Ran out of palettes, default to base and pray
        joker_pb = JOKER_BASE_PB;
    }
    else
    {
        joker_spritesheet_pb_map[joker_spritesheet_idx] = joker_pb;
        memcpy16(
            &pal_obj_mem[PAL_ROW_LEN * joker_pb],
            joker_gfxPal[joker_spritesheet_idx],
            NUM_ELEM_IN_ARR(joker_gfx0Pal)
        );
    }

    return joker_pb;
}
