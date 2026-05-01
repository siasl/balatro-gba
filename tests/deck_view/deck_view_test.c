#include "deck_view.h"

#include <assert.h>

static Card card(u8 suit, u8 rank)
{
    return (Card){
        .suit = suit,
        .rank = rank,
        .enhancement = CARD_ENHANCEMENT_NONE,
        .edition = CARD_EDITION_NONE,
        .seal = CARD_SEAL_NONE,
    };
}

static void test_collect_counts_and_sorts_by_suit_rank_desc(void)
{
    Card draw[] = {card(HEARTS, KING), card(SPADES, ACE)};
    Card hand_card = card(CLUBS, QUEEN);
    Card played_card = card(DIAMONDS, JACK);
    Card discard_card = card(SPADES, TEN);
    CardObject hand_object = {.card = &hand_card};
    CardObject played_object = {.card = &played_card};

    Card* draw_cards[] = {&draw[0], &draw[1]};
    CardObject* hand_cards[] = {&hand_object};
    CardObject* played_cards[] = {&played_object};
    Card* discard_cards[] = {&discard_card};
    DeckViewEntry entries[5];
    DeckViewCounts counts;

    int collected = deck_view_collect_entries(
        draw_cards,
        1,
        hand_cards,
        0,
        played_cards,
        0,
        discard_cards,
        0,
        entries,
        5,
        &counts
    );

    assert(collected == 5);
    assert(counts.draw == 2);
    assert(counts.hand == 1);
    assert(counts.played == 1);
    assert(counts.discard == 1);
    assert(counts.total == 5);
    assert(entries[0].card == &draw[1]);
    assert(entries[0].zone == DECK_VIEW_ZONE_DRAW);
    assert(entries[1].card == &discard_card);
    assert(entries[1].zone == DECK_VIEW_ZONE_DISCARD);
    assert(entries[2].card == &draw[0]);
    assert(entries[2].zone == DECK_VIEW_ZONE_DRAW);
    assert(entries[3].card == &hand_card);
    assert(entries[3].zone == DECK_VIEW_ZONE_HAND);
    assert(entries[4].card == &played_card);
    assert(entries[4].zone == DECK_VIEW_ZONE_PLAYED);
}

static void test_collect_skips_nulls(void)
{
    Card draw = card(HEARTS, TWO);
    Card hand_card = card(SPADES, THREE);
    CardObject hand_null = {.card = NULL};
    CardObject hand_object = {.card = &hand_card};

    Card* draw_cards[] = {NULL, &draw};
    CardObject* hand_cards[] = {&hand_null, NULL, &hand_object};
    DeckViewEntry entries[3];
    DeckViewCounts counts;

    int collected = deck_view_collect_entries(
        draw_cards,
        1,
        hand_cards,
        2,
        NULL,
        -1,
        NULL,
        -1,
        entries,
        3,
        &counts
    );

    assert(collected == 2);
    assert(counts.draw == 1);
    assert(counts.hand == 1);
    assert(counts.played == 0);
    assert(counts.discard == 0);
    assert(counts.total == 2);
    assert(entries[0].card == &hand_card);
    assert(entries[1].card == &draw);
}

static void test_capacity_limits_written_entries_not_counts(void)
{
    Card cards[] = {card(CLUBS, FOUR), card(CLUBS, FIVE), card(CLUBS, SIX)};
    Card* draw_cards[] = {&cards[0], &cards[1], &cards[2]};
    DeckViewEntry entries[2];
    DeckViewCounts counts;

    int collected = deck_view_collect_entries(
        draw_cards,
        2,
        NULL,
        -1,
        NULL,
        -1,
        NULL,
        -1,
        entries,
        2,
        &counts
    );

    assert(collected == 3);
    assert(counts.draw == 3);
    assert(counts.total == 3);
    assert(entries[0].card == &cards[1]);
    assert(entries[1].card == &cards[0]);
}

int main(void)
{
    test_collect_counts_and_sorts_by_suit_rank_desc();
    test_collect_skips_nulls();
    test_capacity_limits_written_entries_not_counts();
    return 0;
}
