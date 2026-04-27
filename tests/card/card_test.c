#include "card.h"

#include <assert.h>

static void assert_effect_is_empty(CardModifierEffect effect)
{
    assert(effect.chips == 0);
    assert(effect.mult == 0);
    assert(effect.xmult == 0);
    assert(effect.money == 0);
}

static void test_card_new_defaults_to_no_modifiers(void)
{
    Card* card = card_new(HEARTS, ACE);

    assert(card != NULL);
    assert(card->enhancement == CARD_ENHANCEMENT_NONE);
    assert(card->edition == CARD_EDITION_NONE);
    assert(card->seal == CARD_SEAL_NONE);
    assert(!card_has_scored_modifier_effect(card));
    assert(!card_has_held_in_hand_modifier_effect(card));
    assert(!card_has_round_end_modifier_effect(card));

    card_destroy(&card);
    assert(card == NULL);
}

static void test_bonus_card_scored_effect(void)
{
    Card card = {.suit = DIAMONDS, .rank = TEN, .enhancement = CARD_ENHANCEMENT_BONUS};
    CardModifierEffect effect = card_get_scored_modifier_effect(&card);

    assert(card_has_scored_modifier_effect(&card));
    assert(effect.chips == CARD_MODIFIER_BONUS_CHIPS);
    assert(effect.mult == 0);
    assert(effect.xmult == 0);
    assert(effect.money == 0);
}

static void test_mult_card_scored_effect(void)
{
    Card card = {.suit = SPADES, .rank = KING, .enhancement = CARD_ENHANCEMENT_MULT};
    CardModifierEffect effect = card_get_scored_modifier_effect(&card);

    assert(card_has_scored_modifier_effect(&card));
    assert(effect.chips == 0);
    assert(effect.mult == CARD_MODIFIER_MULT_BONUS);
    assert(effect.xmult == 0);
    assert(effect.money == 0);
}

static void test_steel_card_only_affects_held_phase(void)
{
    Card card = {.suit = CLUBS, .rank = JACK, .enhancement = CARD_ENHANCEMENT_STEEL};

    assert(!card_has_scored_modifier_effect(&card));
    assert(card_has_held_in_hand_modifier_effect(&card));
    assert(!card_has_round_end_modifier_effect(&card));

    assert_effect_is_empty(card_get_scored_modifier_effect(&card));
    assert(card_get_held_in_hand_modifier_effect(&card).xmult == int2fx(3) / 2);
    assert_effect_is_empty(card_get_round_end_modifier_effect(&card));
}

static void test_gold_card_only_pays_at_round_end(void)
{
    Card card = {.suit = HEARTS, .rank = QUEEN, .enhancement = CARD_ENHANCEMENT_GOLD};
    CardModifierEffect effect = card_get_round_end_modifier_effect(&card);

    assert(!card_has_scored_modifier_effect(&card));
    assert(!card_has_held_in_hand_modifier_effect(&card));
    assert(card_has_round_end_modifier_effect(&card));

    assert(effect.chips == 0);
    assert(effect.mult == 0);
    assert(effect.xmult == 0);
    assert(effect.money == CARD_MODIFIER_GOLD_HELD_MONEY);
}

static void test_wild_card_matches_all_suits_without_other_effects(void)
{
    Card card = {.suit = HEARTS, .rank = FIVE, .enhancement = CARD_ENHANCEMENT_WILD};

    assert(card_is_wild(&card));
    assert(card_has_suit_for_scoring(&card, DIAMONDS));
    assert(card_has_suit_for_scoring(&card, CLUBS));
    assert(card_has_suit_for_scoring(&card, HEARTS));
    assert(card_has_suit_for_scoring(&card, SPADES));
    assert(!card_has_scored_modifier_effect(&card));
    assert(!card_has_held_in_hand_modifier_effect(&card));
    assert(!card_has_round_end_modifier_effect(&card));
}

static void test_null_cards_produce_no_effects(void)
{
    assert(!card_is_wild(NULL));
    assert(!card_has_suit_for_scoring(NULL, HEARTS));
    assert(!card_has_scored_modifier_effect(NULL));
    assert(!card_has_held_in_hand_modifier_effect(NULL));
    assert(!card_has_round_end_modifier_effect(NULL));
    assert_effect_is_empty(card_get_scored_modifier_effect(NULL));
    assert_effect_is_empty(card_get_held_in_hand_modifier_effect(NULL));
    assert_effect_is_empty(card_get_round_end_modifier_effect(NULL));
}

int main(void)
{
    test_card_new_defaults_to_no_modifiers();
    test_bonus_card_scored_effect();
    test_mult_card_scored_effect();
    test_steel_card_only_affects_held_phase();
    test_gold_card_only_pays_at_round_end();
    test_wild_card_matches_all_suits_without_other_effects();
    test_null_cards_produce_no_effects();
    return 0;
}
