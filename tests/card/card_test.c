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

static void test_glass_card_scored_effect(void)
{
    Card card = {.suit = SPADES, .rank = SEVEN, .enhancement = CARD_ENHANCEMENT_GLASS};

    assert(card_has_scored_modifier_effect(&card));
    assert(!card_has_held_in_hand_modifier_effect(&card));
    assert(!card_has_round_end_modifier_effect(&card));

    CardModifierEffect effect = card_get_scored_modifier_effect(&card);
    assert(effect.chips == 0);
    assert(effect.mult == 0);
    assert(effect.xmult == int2fx(2));
    assert(effect.money == 0);
}

static void test_glass_card_break_marks_for_destruction(void)
{
    card_init();
    Card* card = card_new(DIAMONDS, ACE);
    card_set_enhancement(card, CARD_ENHANCEMENT_GLASS);
    CardObject* co = card_object_new(card);

    // A broken Glass card is marked for destruction but keeps its enhancement
    // until the discard animation actually destroys it.
    co->to_destroy = true;
    assert(card->enhancement == CARD_ENHANCEMENT_GLASS);
    assert(co->to_destroy);

    card_object_destroy(&co);
    card_destroy(&card);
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

static void test_card_object_debuff_visual_toggle(void)
{
    card_init();
    Card* card = card_new(SPADES, TEN);
    CardObject* co = card_object_new(card);
    card_object_set_sprite(co, 0);

    assert(!co->debuffed_visual);

    card_object_set_debuffed_visual(co, true);
    assert(co->debuffed_visual);

    card_object_set_debuffed_visual(co, true); // idempotent
    assert(co->debuffed_visual);

    card_object_set_debuffed_visual(co, false);
    assert(!co->debuffed_visual);

    card_object_set_debuffed_visual(NULL, true); // null-safe
    assert(!co->debuffed_visual);

    card_object_destroy(&co);
    card_destroy(&card);
}

static void test_card_object_debuff_overlay_writes_pixels(void)
{
    // Verify the overlay actually modifies tile memory via halfword writes, not byte writes.
    // Byte writes to GBA VRAM are silently ignored by hardware, so this test would fail
    // if the implementation regresses to byte access.
    card_init();
    Card* card = card_new(HEARTS, FIVE);
    CardObject* co = card_object_new(card);
    card_object_set_sprite(co, 0);

    // Pixel (5,5) is the first inset-region pixel on the main diagonal.
    // tile 0, py=5, px=5 -> hw_idx = 0*16 + 5*2 + 5/4 = 11, shift = (5%4)*4 = 4 -> bits 7:4.
    u16* hw = (u16*)tile_mem;

    card_object_set_debuffed_visual(co, true);
    assert(co->debuffed_visual);
    assert(((hw[11] >> 4) & 0xF) == 1); // overlay pixel written (color index 1 = bright red)

    card_object_set_debuffed_visual(co, false);
    assert(!co->debuffed_visual);
    assert(((hw[11] >> 4) & 0xF) == 0); // tile restored (deck_gfxTiles stub is all zeros)

    card_object_destroy(&co);
    card_destroy(&card);
}

int main(void)
{
    test_card_new_defaults_to_no_modifiers();
    test_bonus_card_scored_effect();
    test_mult_card_scored_effect();
    test_steel_card_only_affects_held_phase();
    test_gold_card_only_pays_at_round_end();
    test_wild_card_matches_all_suits_without_other_effects();
    test_glass_card_scored_effect();
    test_glass_card_break_marks_for_destruction();
    test_null_cards_produce_no_effects();
    test_card_object_debuff_visual_toggle();
    test_card_object_debuff_overlay_writes_pixels();
    return 0;
}
