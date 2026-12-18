#ifndef BLIND_H
#define BLIND_H

#ifdef BLIND_HOST_TEST
#include <stdbool.h>
#include <stdint.h>

typedef int16_t s16;
typedef int32_t s32;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t FIXED;

typedef struct Card Card;
typedef struct Sprite Sprite;

// Mirror of enum HandType in include/game.h for host-side tests. Keep ordering in sync.
enum HandType
{
    NONE,
    HIGH_CARD,
    PAIR,
    TWO_PAIR,
    THREE_OF_A_KIND,
    STRAIGHT,
    FLUSH,
    FULL_HOUSE,
    FOUR_OF_A_KIND,
    STRAIGHT_FLUSH,
    ROYAL_FLUSH,
    FIVE_OF_A_KIND,
    FLUSH_HOUSE,
    FLUSH_FIVE
};

#define UNDEFINED          -1
#define MAX_HAND_SIZE      16
#define MAX_SELECTION_SIZE 5
#define TILE_SIZE          32
#else
#include "game.h"
#include "sprite.h"
#endif

// The GBA's max uint value is around 4 billion, so we're going to not add endless mode for
// simplicity's sake
#define MAX_ANTE 8

#define NORMAL_BLIND_PB 1
#define BOSS_BLIND_PB   2

#define BLIND_BASE_LAYER            (MAX_HAND_SIZE + MAX_SELECTION_SIZE)
#define PLAYING_BLIND_TOKEN_LAYER   0
#define ROUND_END_BLIND_TOKEN_LAYER 1
#define SMALL_BLIND_TOKEN_LAYER     2
#define BIG_BLIND_TOKEN_LAYER       3
#define BOSS_BLIND_TOKEN_LAYER      4

#define BLIND_SPRITE_OFFSET    16
#define BLIND_SPRITE_COPY_SIZE (BLIND_SPRITE_OFFSET * TILE_SIZE)

#define BLIND_TOKENS_PER_SPRITESHEET 2
#define BLIND_TOKEN_PALETTE_SIZE     8

// Order of the Blind sprites' colors as encoded in the files' palettes with Aseprite
enum BlindColorIndex
{
    BLIND_TEXT_COLOR_INDEX = 1,
    BLIND_SHADOW_COLOR_INDEX,
    BLIND_HIGHLIGHT_COLOR_INDEX,
    BLIND_MAIN_COLOR_INDEX,
    BLIND_BACKGROUND_MAIN_COLOR_INDEX,
    BLIND_BACKGROUND_SECONDARY_COLOR_INDEX,
    BLIND_BACKGROUND_SHADOW_COLOR_INDEX,
};

// clang-format off
enum BlindType
{
    // Normal Blinds
    BLIND_TYPE_SMALL,
    BLIND_TYPE_BIG,

    // Boss Blinds
    BLIND_TYPE_BOSS,

    BLIND_TYPE_HOOK = BLIND_TYPE_BOSS,
    BLIND_TYPE_OX,
    BLIND_TYPE_HOUSE,
    BLIND_TYPE_WALL,
    BLIND_TYPE_WHEEL,
    BLIND_TYPE_ARM,
    BLIND_TYPE_CLUB,
    BLIND_TYPE_FISH,
    BLIND_TYPE_PSYCHIC,
    BLIND_TYPE_GOAD,
    BLIND_TYPE_WATER,
    BLIND_TYPE_WINDOW,
    BLIND_TYPE_MANACLE,
    BLIND_TYPE_EYE,
    BLIND_TYPE_MOUTH,
    BLIND_TYPE_PLANT,
    BLIND_TYPE_SERPENT,
    BLIND_TYPE_PILLAR,
    BLIND_TYPE_NEEDLE,
    BLIND_TYPE_HEAD,
    BLIND_TYPE_TOOTH,
    BLIND_TYPE_FLINT,
    BLIND_TYPE_MARK,

    // Showdown Blinds
    BLIND_TYPE_SHOWDOWN,

    BLIND_TYPE_ACORN = BLIND_TYPE_SHOWDOWN,
    BLIND_TYPE_LEAF,
    BLIND_TYPE_VESSEL,
    BLIND_TYPE_HEART,
    BLIND_TYPE_BELL,

    // End of Blinds' list
    BLIND_TYPE_MAX
};
// clang-format on

enum BlindState
{
    BLIND_STATE_CURRENT,
    BLIND_STATE_UPCOMING,
    BLIND_STATE_DEFEATED,
    BLIND_STATE_SKIPPED,
    BLIND_STATE_MAX,
};

typedef enum BlindEffectKind
{
    BLIND_EFFECT_NONE,
    BLIND_EFFECT_SCORE_MULT,
    BLIND_EFFECT_DISABLE_DISCARDS,
    BLIND_EFFECT_ONE_HAND,
    BLIND_EFFECT_DEBUFF_SUIT,
    // Phase 3 hand-restriction effects. Validated in source/game.c before HAND_PLAY.
    BLIND_EFFECT_REQUIRE_UNIQUE_HANDS,     // The Eye: each hand type may be played at most once.
    BLIND_EFFECT_REQUIRE_SINGLE_HAND_TYPE, // The Mouth: first played hand type locks the round.
    BLIND_EFFECT_EXACT_CARDS_PLAYED,       // The Psychic: must play exactly param0 cards.
} BlindEffectKind;

typedef struct
{
    BlindEffectKind kind;
    s16 param0;
    s16 param1;
} BlindEffect;

typedef struct
{
    enum BlindType type;
    FIXED score_req_multipler;
    s32 reward;
    BlindEffect effect;
} Blind;

void blind_init();

void blind_set_boss_graphics(const unsigned int* tiles, const u16* palette);

u32 blind_get_requirement(enum BlindType type, int ante);
int blind_get_reward(enum BlindType type);
const char* blind_get_display_name(enum BlindType type);
const char* blind_get_effect_description(enum BlindType type);
const BlindEffect* blind_get_effect(enum BlindType type);
int blind_get_debuffed_suit(enum BlindType type);
bool blind_card_is_debuffed(enum BlindType type, const Card* card);
int blind_get_hand_limit(enum BlindType type, int base_hands);
int blind_get_discard_limit(enum BlindType type, int base_discards);

// Returns 0 if the blind has no exact-cards-played requirement, else the required count.
int blind_get_exact_cards_required(enum BlindType type);

// Pure host-testable hand-type restriction helpers. Caller passes the per-round tracking
// state explicitly so these can be unit-tested without the GBA runtime.
//
// played_mask: bit i set means hand type i has already been played this round.
// locked_hand_type: the first hand type played this round, or NONE if none yet.
bool blind_eye_allows(u16 played_mask, enum HandType hand_type);
bool blind_mouth_allows(enum HandType locked_hand_type, enum HandType hand_type);
bool blind_psychic_allows(enum BlindType type, int cards_to_play);
bool blind_hand_type_is_allowed(
    enum BlindType type,
    enum HandType hand_type,
    u16 played_mask,
    enum HandType locked_hand_type
);
u16 blind_get_color(enum BlindType type, enum BlindColorIndex index);

void init_unbeaten_blinds_list(bool showdown);
enum BlindType roll_blind_type(bool showdown);
void set_blind_beaten(enum BlindType type);

void apply_blind_colors(enum BlindType type);
void apply_blind_tiles(enum BlindType type, int layer);
Sprite* blind_token_new(enum BlindType type, int x, int y, int sprite_index);

#endif // BLIND_H
