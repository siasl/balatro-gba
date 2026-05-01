#ifndef CARD_H
#define CARD_H

#include "sprite.h"

#include <maxmod.h>
#include <tonc.h>

#define MAX_CARDS           (NUM_SUITS * NUM_RANKS)
#define MAX_RUN_CARDS       96
#define MAX_CARDS_ON_SCREEN 16

#define CARD_TID            0
#define CARD_SPRITE_OFFSET  16
#define CARD_PB             0
#define CARD_STARTING_LAYER 0

// Card suits
#define DIAMONDS  0
#define CLUBS     1
#define HEARTS    2
#define SPADES    3
#define NUM_SUITS 4

// Card ranks
#define TWO         0
#define THREE       1
#define FOUR        2
#define FIVE        3
#define SIX         4
#define SEVEN       5
#define EIGHT       6
#define NINE        7
#define TEN         8
#define JACK        9
#define QUEEN       10
#define KING        11
#define ACE         12
#define NUM_RANKS   13
#define RANK_OFFSET 2 // Because the first rank is 2 and ranks start at 0

#define IMPOSSIBLY_HIGH_CARD_VALUE 100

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

typedef enum CardEdition
{
    CARD_EDITION_NONE,
    CARD_EDITION_FOIL,
    CARD_EDITION_HOLOGRAPHIC,
    CARD_EDITION_POLYCHROME,
} CardEdition;

typedef enum CardSeal
{
    CARD_SEAL_NONE,
    CARD_SEAL_GOLD,
    CARD_SEAL_RED,
    CARD_SEAL_BLUE,
    CARD_SEAL_PURPLE,
} CardSeal;

typedef struct Card
{
    u8 suit;
    u8 rank;
    u8 enhancement;
    u8 edition;
    u8 seal;
} Card;

typedef struct CardObject
{
    Card* card;
    SpriteObject* sprite_object;
    int sprite_layer;
    bool debuffed_visual;
    bool selected;
    bool to_destroy;
} CardObject;

typedef struct CardModifierEffect
{
    u32 chips;
    u32 mult;
    FIXED xmult;
    u32 money;
} CardModifierEffect;

#define CARD_MODIFIER_BONUS_CHIPS               30
#define CARD_MODIFIER_MULT_BONUS                4
#define CARD_MODIFIER_GOLD_HELD_MONEY           3
#define CARD_MODIFIER_STEEL_XMULT_NUMERATOR     3
#define CARD_MODIFIER_STEEL_XMULT_DENOMINATOR   2
#define CARD_MODIFIER_GLASS_XMULT_NUMERATOR     2
#define CARD_MODIFIER_GLASS_XMULT_DENOMINATOR   1
#define CARD_MODIFIER_GLASS_BREAK_CHANCE_DENOM  4

// Card functions
void card_init();

// Card methods
Card* card_new(u8 suit, u8 rank);
void card_destroy(Card** card);
u8 card_get_value(Card* card);
void card_set_enhancement(Card* card, CardEnhancement enhancement);
void card_set_edition(Card* card, CardEdition edition);
void card_set_seal(Card* card, CardSeal seal);
bool card_is_wild(const Card* card);
bool card_has_suit_for_scoring(const Card* card, u8 suit);
bool card_has_scored_modifier_effect(const Card* card);
bool card_has_held_in_hand_modifier_effect(const Card* card);
bool card_has_round_end_modifier_effect(const Card* card);
CardModifierEffect card_get_scored_modifier_effect(const Card* card);
CardModifierEffect card_get_held_in_hand_modifier_effect(const Card* card);
CardModifierEffect card_get_round_end_modifier_effect(const Card* card);

// CardObject methods
CardObject* card_object_new(Card* card);
void card_object_destroy(CardObject** card_object);
void card_object_update(CardObject* card_object); // Update the card object position and scale
void card_object_set_sprite(CardObject* card_object, int layer);
void card_object_set_debuffed_visual(CardObject* card_object, bool debuffed);
void card_object_refresh_visual(CardObject* card_object);
void card_object_shake(CardObject* card_object, mm_word sound_id);

void card_object_set_selected(CardObject* card_object, bool selected);
bool card_object_is_selected(CardObject* card_object);
Sprite* card_object_get_sprite(CardObject* card_object);

#endif // CARD_H
