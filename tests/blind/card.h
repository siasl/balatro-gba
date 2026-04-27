#ifndef CARD_H
#define CARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DIAMONDS  0
#define CLUBS     1
#define HEARTS    2
#define SPADES    3
#define NUM_SUITS 4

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

typedef struct Card
{
    uint8_t suit;
    uint8_t rank;
    uint8_t enhancement;
    uint8_t edition;
    uint8_t seal;
} Card;

static inline bool card_is_wild(const Card* card)
{
    return card != NULL && card->enhancement == CARD_ENHANCEMENT_WILD;
}

static inline bool card_has_suit_for_scoring(const Card* card, uint8_t suit)
{
    if (card == NULL || suit >= NUM_SUITS)
    {
        return false;
    }

    return card_is_wild(card) || card->suit == suit;
}

#endif
