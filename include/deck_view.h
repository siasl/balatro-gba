#ifndef DECK_VIEW_H
#define DECK_VIEW_H

#include "card.h"

typedef enum DeckViewZone
{
    DECK_VIEW_ZONE_DRAW,
    DECK_VIEW_ZONE_HAND,
    DECK_VIEW_ZONE_PLAYED,
    DECK_VIEW_ZONE_DISCARD,
} DeckViewZone;

typedef struct DeckViewEntry
{
    const Card* card;
    DeckViewZone zone;
} DeckViewEntry;

typedef struct DeckViewCounts
{
    int draw;
    int hand;
    int played;
    int discard;
    int total;
} DeckViewCounts;

int deck_view_collect_entries(
    Card* const* draw_cards,
    int draw_top,
    CardObject* const* hand_cards,
    int hand_top,
    CardObject* const* played_cards,
    int played_top,
    Card* const* discard_cards,
    int discard_top,
    DeckViewEntry* entries,
    int entry_capacity,
    DeckViewCounts* counts
);

#endif // DECK_VIEW_H
