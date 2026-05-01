#include "deck_view.h"

#include <string.h>

static void deck_view_append_entry(
    DeckViewEntry* entries,
    int entry_capacity,
    int* entry_count,
    const Card* card,
    DeckViewZone zone
)
{
    if (card == NULL)
    {
        return;
    }

    if (entries != NULL && *entry_count < entry_capacity)
    {
        entries[*entry_count] = (DeckViewEntry){.card = card, .zone = zone};
    }
    (*entry_count)++;
}

static int deck_view_suit_sort_key(const Card* card)
{
    if (card == NULL || card->suit >= NUM_SUITS)
    {
        return -1;
    }
    return card->suit;
}

static int deck_view_rank_sort_key(const Card* card)
{
    if (card == NULL || card->rank >= NUM_RANKS)
    {
        return -1;
    }
    return card->rank;
}

static bool deck_view_entry_is_before(DeckViewEntry lhs, DeckViewEntry rhs)
{
    int lhs_suit = deck_view_suit_sort_key(lhs.card);
    int rhs_suit = deck_view_suit_sort_key(rhs.card);
    if (lhs_suit != rhs_suit)
    {
        return lhs_suit > rhs_suit;
    }

    int lhs_rank = deck_view_rank_sort_key(lhs.card);
    int rhs_rank = deck_view_rank_sort_key(rhs.card);
    if (lhs_rank != rhs_rank)
    {
        return lhs_rank > rhs_rank;
    }

    return false;
}

static void deck_view_sort_entries(DeckViewEntry* entries, int entry_count)
{
    if (entries == NULL || entry_count <= 1)
    {
        return;
    }

    for (int i = 1; i < entry_count; i++)
    {
        DeckViewEntry current = entries[i];
        int j = i - 1;
        while (j >= 0 && deck_view_entry_is_before(current, entries[j]))
        {
            entries[j + 1] = entries[j];
            j--;
        }
        entries[j + 1] = current;
    }
}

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
)
{
    DeckViewCounts local_counts = {0};
    int entry_count = 0;

    if (entries != NULL && entry_capacity > 0)
    {
        memset(entries, 0, sizeof(entries[0]) * entry_capacity);
    }

    for (int i = 0; draw_cards != NULL && i <= draw_top; i++)
    {
        if (draw_cards[i] == NULL)
        {
            continue;
        }
        local_counts.draw++;
        deck_view_append_entry(
            entries,
            entry_capacity,
            &entry_count,
            draw_cards[i],
            DECK_VIEW_ZONE_DRAW
        );
    }

    for (int i = 0; hand_cards != NULL && i <= hand_top; i++)
    {
        if (hand_cards[i] == NULL || hand_cards[i]->card == NULL)
        {
            continue;
        }
        local_counts.hand++;
        deck_view_append_entry(
            entries,
            entry_capacity,
            &entry_count,
            hand_cards[i]->card,
            DECK_VIEW_ZONE_HAND
        );
    }

    for (int i = 0; played_cards != NULL && i <= played_top; i++)
    {
        if (played_cards[i] == NULL || played_cards[i]->card == NULL)
        {
            continue;
        }
        local_counts.played++;
        deck_view_append_entry(
            entries,
            entry_capacity,
            &entry_count,
            played_cards[i]->card,
            DECK_VIEW_ZONE_PLAYED
        );
    }

    for (int i = 0; discard_cards != NULL && i <= discard_top; i++)
    {
        if (discard_cards[i] == NULL)
        {
            continue;
        }
        local_counts.discard++;
        deck_view_append_entry(
            entries,
            entry_capacity,
            &entry_count,
            discard_cards[i],
            DECK_VIEW_ZONE_DISCARD
        );
    }

    local_counts.total =
        local_counts.draw + local_counts.hand + local_counts.played + local_counts.discard;

    if (counts != NULL)
    {
        *counts = local_counts;
    }

    int written_entries = entry_count < entry_capacity ? entry_count : entry_capacity;
    deck_view_sort_entries(entries, written_entries);

    return entry_count;
}
