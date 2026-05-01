#include "card.h"

#include "deck_gfx.h"
#include "graphic_utils.h"

#include <maxmod.h>
#include <stdlib.h>
#include <string.h>

// Audio
#include "pool.h"
#include "soundbank.h"

// Card sprites lookup table. First index is the suit, second index is the rank. The value is the
// tile index.
const static u16 _card_sprite_lut[NUM_SUITS][NUM_RANKS] = {
    {0,   16,  32,  48,  64,  80,  96,  112, 128, 144, 160, 176, 192},
    {208, 224, 240, 256, 272, 288, 304, 320, 336, 352, 368, 384, 400},
    {416, 432, 448, 464, 480, 496, 512, 528, 544, 560, 576, 592, 608},
    {624, 640, 656, 672, 688, 704, 720, 736, 752, 768, 784, 800, 816}
};

#define CARD_DEBUFF_X_COLOR_IDX 1  // palette index 1: bright red (0x30DE)
#define CARD_DEBUFF_X_INSET     5  // pixels from the sprite edge; keeps X inside the card face
#define CARD_SPRITE_LAYER_UNSET -1

#define CARD_COLOR_PINK_RED_IDX   1
#define CARD_COLOR_LIGHT_GRAY_IDX 2
#define CARD_COLOR_DARK_TEAL_IDX  3
#define CARD_COLOR_NEAR_WHITE_IDX 4
#define CARD_COLOR_BLUE_IDX       6
#define CARD_COLOR_CORAL_IDX      7
#define CARD_COLOR_DARK_BLUE_IDX  8
#define CARD_COLOR_WHITE_IDX      9
#define CARD_COLOR_RED_IDX        11
#define CARD_COLOR_GLASS_FACE_IDX 12
#define CARD_COLOR_GOLD_FACE_IDX  13
#define CARD_COLOR_STEEL_FACE_IDX 14

#define CARD_COLOR_GLASS_FACE 0x7FB9
#define CARD_COLOR_GOLD_FACE  0x275F
#define CARD_COLOR_STEEL_FACE 0x4E2F

static void card_object_write_sprite_tiles(CardObject* card_object);
static void card_object_apply_enhancement_visual(CardObject* card_object);
static void card_object_draw_debuff_x_overlay(CardObject* card_object);
static u8 card_visual_get_pixel(u32* card_tiles, int x, int y);
static void card_visual_set_pixel(u32* card_tiles, int x, int y, u8 color_idx);
static void card_visual_replace_color(u32* card_tiles, u8 from_color_idx, u8 to_color_idx);
static void card_visual_replace_border_color(u32* card_tiles, u8 from_color_idx, u8 to_color_idx);
static void card_visual_replace_face_highlight_color(u32* card_tiles, u8 to_color_idx);
static void card_visual_apply_wild(CardObject* card_object, u32* card_tiles);
static u8 card_suit_color_idx(const Card* card);
static bool card_visual_is_rank_corner(int x, int y);

static CardModifierEffect card_modifier_effect_none(void)
{
    return (CardModifierEffect){
        .chips = 0,
        .mult = 0,
        .xmult = 0,
        .money = 0,
    };
}

void card_init()
{
    GRIT_CPY(&pal_obj_mem[CARD_PB], deck_gfxPal);
    pal_obj_mem[CARD_COLOR_GLASS_FACE_IDX] = CARD_COLOR_GLASS_FACE;
    pal_obj_mem[CARD_COLOR_GOLD_FACE_IDX] = CARD_COLOR_GOLD_FACE;
    pal_obj_mem[CARD_COLOR_STEEL_FACE_IDX] = CARD_COLOR_STEEL_FACE;
}

// Card methods
Card* card_new(u8 suit, u8 rank)
{
    Card* card = POOL_GET(Card);

    card->suit = suit;
    card->rank = rank;
    card->enhancement = CARD_ENHANCEMENT_NONE;
    card->edition = CARD_EDITION_NONE;
    card->seal = CARD_SEAL_NONE;

    return card;
}

void card_destroy(Card** card)
{
    POOL_FREE(Card, *card);
    *card = NULL;
}

u8 card_get_value(Card* card)
{
    if (card->rank == JACK || card->rank == QUEEN || card->rank == KING)
    {
        return 10; // Face cards are worth 10
    }
    else if (card->rank == ACE)
    {
        return 11; // Ace is worth 11
    }
    else
    {
        return card->rank + RANK_OFFSET; // 2-10 are worth their rank + RANK_OFFSET
    }

    return 0; // Should never reach here, but just in case
}

void card_set_enhancement(Card* card, CardEnhancement enhancement)
{
    if (card == NULL)
        return;
    card->enhancement = enhancement;
}

void card_set_edition(Card* card, CardEdition edition)
{
    if (card == NULL)
        return;
    card->edition = edition;
}

void card_set_seal(Card* card, CardSeal seal)
{
    if (card == NULL)
        return;
    card->seal = seal;
}

bool card_is_wild(const Card* card)
{
    return card != NULL && card->enhancement == CARD_ENHANCEMENT_WILD;
}

bool card_has_suit_for_scoring(const Card* card, u8 suit)
{
    if (card == NULL || suit >= NUM_SUITS)
        return false;
    return card_is_wild(card) || card->suit == suit;
}

bool card_has_scored_modifier_effect(const Card* card)
{
    if (card == NULL)
        return false;

    switch (card->enhancement)
    {
        case CARD_ENHANCEMENT_BONUS:
        case CARD_ENHANCEMENT_MULT:
        case CARD_ENHANCEMENT_GLASS:
            return true;
        default:
            return false;
    }
}

bool card_has_held_in_hand_modifier_effect(const Card* card)
{
    return card != NULL && card->enhancement == CARD_ENHANCEMENT_STEEL;
}

bool card_has_round_end_modifier_effect(const Card* card)
{
    return card != NULL && card->enhancement == CARD_ENHANCEMENT_GOLD;
}

CardModifierEffect card_get_scored_modifier_effect(const Card* card)
{
    CardModifierEffect effect = card_modifier_effect_none();

    if (card == NULL)
        return effect;

    switch (card->enhancement)
    {
        case CARD_ENHANCEMENT_BONUS:
            effect.chips = CARD_MODIFIER_BONUS_CHIPS;
            break;
        case CARD_ENHANCEMENT_MULT:
            effect.mult = CARD_MODIFIER_MULT_BONUS;
            break;
        case CARD_ENHANCEMENT_GLASS:
            effect.xmult = int2fx(CARD_MODIFIER_GLASS_XMULT_NUMERATOR) /
                           CARD_MODIFIER_GLASS_XMULT_DENOMINATOR;
            break;
        default:
            break;
    }

    return effect;
}

CardModifierEffect card_get_held_in_hand_modifier_effect(const Card* card)
{
    CardModifierEffect effect = card_modifier_effect_none();

    if (card != NULL && card->enhancement == CARD_ENHANCEMENT_STEEL)
    {
        effect.xmult =
            int2fx(CARD_MODIFIER_STEEL_XMULT_NUMERATOR) / CARD_MODIFIER_STEEL_XMULT_DENOMINATOR;
    }

    return effect;
}

CardModifierEffect card_get_round_end_modifier_effect(const Card* card)
{
    CardModifierEffect effect = card_modifier_effect_none();

    if (card != NULL && card->enhancement == CARD_ENHANCEMENT_GOLD)
        effect.money = CARD_MODIFIER_GOLD_HELD_MONEY;

    return effect;
}

// CardObject methods
CardObject* card_object_new(Card* card)
{
    CardObject* card_object = POOL_GET(CardObject);

    card_object->card = card;
    card_object->sprite_object = sprite_object_new();
    card_object->sprite_layer = CARD_SPRITE_LAYER_UNSET;
    card_object->debuffed_visual = false;
    card_object->selected = false;
    card_object->to_destroy = false;

    return card_object;
}

void card_object_destroy(CardObject** card_object)
{
    if (*card_object == NULL)
        return;
    sprite_object_destroy(&((*card_object)->sprite_object));
    POOL_FREE(CardObject, *card_object);
    *card_object = NULL;
}

void card_object_update(CardObject* card_object)
{
    if (card_object == NULL)
        return;
    sprite_object_update(card_object->sprite_object);
}

void card_object_set_sprite(CardObject* card_object, int layer)
{
    int tile_index = CARD_TID + (layer * CARD_SPRITE_OFFSET);
    card_object->sprite_layer = layer;
    card_object_write_sprite_tiles(card_object);

    Sprite* sprite = sprite_new(
        ATTR0_SQUARE | ATTR0_4BPP | ATTR0_AFF,
        ATTR1_SIZE_32,
        tile_index,
        0,
        layer + CARD_STARTING_LAYER
    );
    sprite_object_set_sprite(card_object->sprite_object, sprite);
}

void card_object_set_debuffed_visual(CardObject* card_object, bool debuffed)
{
    if (card_object == NULL || card_object->debuffed_visual == debuffed)
        return;

    card_object->debuffed_visual = debuffed;
    card_object_write_sprite_tiles(card_object);
}

void card_object_refresh_visual(CardObject* card_object)
{
    if (card_object == NULL)
        return;
    card_object_write_sprite_tiles(card_object);
}

void card_object_shake(CardObject* card_object, mm_word sound_id)
{
    sprite_object_shake(card_object->sprite_object, sound_id);
}

void card_object_set_selected(CardObject* card_object, bool selected)
{
    if (card_object == NULL)
        return;
    card_object->selected = selected;
}

bool card_object_is_selected(CardObject* card_object)
{
    if (card_object == NULL)
        return false;
    return card_object->selected;
}

Sprite* card_object_get_sprite(CardObject* card_object)
{
    if (card_object == NULL)
        return NULL;
    return sprite_object_get_sprite(card_object->sprite_object);
}

static void card_object_write_sprite_tiles(CardObject* card_object)
{
    if (card_object == NULL || card_object->card == NULL ||
        card_object->sprite_layer == CARD_SPRITE_LAYER_UNSET)
    {
        return;
    }

    int tile_index = CARD_TID + (card_object->sprite_layer * CARD_SPRITE_OFFSET);
    memcpy32(
        &tile_mem[TILE_MEM_OBJ_CHARBLOCK0_IDX][tile_index],
        &deck_gfxTiles
            [_card_sprite_lut[card_object->card->suit][card_object->card->rank] * TILE_SIZE],
        TILE_SIZE * CARD_SPRITE_OFFSET
    );

    card_object_apply_enhancement_visual(card_object);

    if (card_object->debuffed_visual)
    {
        card_object_draw_debuff_x_overlay(card_object);
    }
}

static void card_object_apply_enhancement_visual(CardObject* card_object)
{
    Card* card = card_object->card;
    if (card == NULL || card->enhancement == CARD_ENHANCEMENT_NONE)
    {
        return;
    }

    int tile_index = CARD_TID + (card_object->sprite_layer * CARD_SPRITE_OFFSET);
    u32* card_tiles = (u32*)&tile_mem[TILE_MEM_OBJ_CHARBLOCK0_IDX][tile_index];
    switch (card->enhancement)
    {
        case CARD_ENHANCEMENT_BONUS:
            card_visual_replace_border_color(
                card_tiles,
                CARD_COLOR_LIGHT_GRAY_IDX,
                CARD_COLOR_BLUE_IDX
            );
            break;

        case CARD_ENHANCEMENT_MULT:
            card_visual_replace_border_color(
                card_tiles,
                CARD_COLOR_LIGHT_GRAY_IDX,
                CARD_COLOR_RED_IDX
            );
            break;

        case CARD_ENHANCEMENT_WILD:
            card_visual_apply_wild(card_object, card_tiles);
            break;

        case CARD_ENHANCEMENT_GLASS:
            card_visual_replace_face_highlight_color(card_tiles, CARD_COLOR_GLASS_FACE_IDX);
            break;

        case CARD_ENHANCEMENT_STEEL:
            card_visual_replace_face_highlight_color(card_tiles, CARD_COLOR_STEEL_FACE_IDX);
            break;

        case CARD_ENHANCEMENT_GOLD:
            card_visual_replace_face_highlight_color(card_tiles, CARD_COLOR_GOLD_FACE_IDX);
            break;

        default:
            break;
    }
}

static void card_object_draw_debuff_x_overlay(CardObject* card_object)
{
    int tile_index = CARD_TID + (card_object->sprite_layer * CARD_SPRITE_OFFSET);
    u32* card_tiles = (u32*)&tile_mem[TILE_MEM_OBJ_CHARBLOCK0_IDX][tile_index];

    for (int y = CARD_DEBUFF_X_INSET; y < CARD_SPRITE_SIZE - CARD_DEBUFF_X_INSET; y++)
    {
        for (int x = CARD_DEBUFF_X_INSET; x < CARD_SPRITE_SIZE - CARD_DEBUFF_X_INSET; x++)
        {
            if (abs(x - y) <= 1 || abs(x - ((CARD_SPRITE_SIZE - 1) - y)) <= 1)
            {
                card_visual_set_pixel(card_tiles, x, y, CARD_DEBUFF_X_COLOR_IDX);
            }
        }
    }
}

static u8 card_visual_get_pixel(u32* card_tiles, int x, int y)
{
    u16* hw_tiles = (u16*)card_tiles;
    int tile_idx = (y / 8) * 4 + (x / 8);
    int px = x % 8;
    int py = y % 8;
    int hw_idx = tile_idx * 16 + py * 2 + px / 4;
    int shift = (px % 4) * 4;
    return (hw_tiles[hw_idx] >> shift) & 0x0F;
}

static void card_visual_set_pixel(u32* card_tiles, int x, int y, u8 color_idx)
{
    // GBA VRAM does not support 8-bit writes — they are silently ignored by the hardware.
    // Use a 16-bit read-modify-write instead.
    u16* hw_tiles = (u16*)card_tiles;
    int tile_idx = (y / 8) * 4 + (x / 8);
    int px = x % 8;
    int py = y % 8;
    int hw_idx = tile_idx * 16 + py * 2 + px / 4; // 16 halfwords per 4bpp tile
    int shift = (px % 4) * 4;                      // nibble position within the halfword
    u16 mask = (u16)(0x000F << shift);
    hw_tiles[hw_idx] = (hw_tiles[hw_idx] & ~mask) | (u16)((color_idx & 0x0F) << shift);
}

static void card_visual_replace_color(u32* card_tiles, u8 from_color_idx, u8 to_color_idx)
{
    u16* hw_tiles = (u16*)card_tiles;
    u16 from = from_color_idx & 0x0F;
    u16 to = to_color_idx & 0x0F;

    for (int i = 0; i < CARD_SPRITE_OFFSET * 16; i++)
    {
        u16 value = hw_tiles[i];
        if ((value & 0x000F) == from)
            value = (value & 0xFFF0) | to;
        if (((value >> 4) & 0x000F) == from)
            value = (value & 0xFF0F) | (to << 4);
        if (((value >> 8) & 0x000F) == from)
            value = (value & 0xF0FF) | (to << 8);
        if (((value >> 12) & 0x000F) == from)
            value = (value & 0x0FFF) | (to << 12);
        hw_tiles[i] = value;
    }
}

static void card_visual_replace_border_color(u32* card_tiles, u8 from_color_idx, u8 to_color_idx)
{
    for (int y = 0; y <= 1; y++)
    {
        for (int x = 0; x < CARD_SPRITE_SIZE; x++)
        {
            if (card_visual_get_pixel(card_tiles, x, y) == from_color_idx)
            {
                card_visual_set_pixel(card_tiles, x, y, to_color_idx);
            }
        }
    }

    for (int y = 30; y < CARD_SPRITE_SIZE; y++)
    {
        for (int x = 0; x < CARD_SPRITE_SIZE; x++)
        {
            if (card_visual_get_pixel(card_tiles, x, y) == from_color_idx)
            {
                card_visual_set_pixel(card_tiles, x, y, to_color_idx);
            }
        }
    }

    for (int y = 2; y < 30; y++)
    {
        for (int x = 0; x <= 5; x++)
        {
            if (card_visual_get_pixel(card_tiles, x, y) == from_color_idx)
            {
                card_visual_set_pixel(card_tiles, x, y, to_color_idx);
            }
        }

        for (int x = 26; x < CARD_SPRITE_SIZE; x++)
        {
            if (card_visual_get_pixel(card_tiles, x, y) == from_color_idx)
            {
                card_visual_set_pixel(card_tiles, x, y, to_color_idx);
            }
        }
    }
}

static void card_visual_replace_face_highlight_color(u32* card_tiles, u8 to_color_idx)
{
    card_visual_replace_color(card_tiles, CARD_COLOR_WHITE_IDX, to_color_idx);
    card_visual_replace_color(card_tiles, CARD_COLOR_NEAR_WHITE_IDX, to_color_idx);
}

static void card_visual_apply_wild(CardObject* card_object, u32* card_tiles)
{
    u8 suit_color_idx = card_suit_color_idx(card_object->card);

    for (int y = 0; y < CARD_SPRITE_SIZE; y++)
    {
        for (int x = 0; x < CARD_SPRITE_SIZE; x++)
        {
            if (!card_visual_is_rank_corner(x, y) &&
                card_visual_get_pixel(card_tiles, x, y) == suit_color_idx)
            {
                card_visual_set_pixel(card_tiles, x, y, CARD_COLOR_WHITE_IDX);
            }
        }
    }
}

static u8 card_suit_color_idx(const Card* card)
{
    switch (card->suit)
    {
        case DIAMONDS:
            return CARD_COLOR_CORAL_IDX;
        case CLUBS:
            return CARD_COLOR_DARK_TEAL_IDX;
        case HEARTS:
            return CARD_COLOR_PINK_RED_IDX;
        case SPADES:
            return CARD_COLOR_DARK_BLUE_IDX;
        default:
            return CARD_COLOR_WHITE_IDX;
    }
}

static bool card_visual_is_rank_corner(int x, int y)
{
    return (x <= 10 && y <= 10) || (x >= 21 && y >= 21);
}
