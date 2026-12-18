#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "blind.h"
#include "card.h"

static Card make_card(uint8_t suit, CardEnhancement enhancement)
{
    Card card = {
        .suit = suit,
        .rank = 0,
        .enhancement = enhancement,
        .edition = 0,
        .seal = 0,
    };
    return card;
}

static void test_blind_requirements_include_effect_multiplier(void)
{
    assert(blind_get_requirement(BLIND_TYPE_SMALL, 1) == 300);
    assert(blind_get_requirement(BLIND_TYPE_BIG, 1) == 450);
    assert(blind_get_requirement(BLIND_TYPE_WALL, 1) == 1200);
    assert(blind_get_requirement(BLIND_TYPE_VESSEL, 8) == 300000);
}

static void test_blind_effect_queries(void)
{
    const BlindEffect* wall_effect = blind_get_effect(BLIND_TYPE_WALL);
    assert(wall_effect->kind == BLIND_EFFECT_SCORE_MULT);
    assert(wall_effect->param0 > 0);

    const BlindEffect* water_effect = blind_get_effect(BLIND_TYPE_WATER);
    assert(water_effect->kind == BLIND_EFFECT_DISABLE_DISCARDS);

    const BlindEffect* needle_effect = blind_get_effect(BLIND_TYPE_NEEDLE);
    assert(needle_effect->kind == BLIND_EFFECT_ONE_HAND);
    assert(needle_effect->param0 == 1);
}

static void test_blind_display_text(void)
{
    assert(strcmp(blind_get_display_name(BLIND_TYPE_WALL), "The Wall") == 0);
    assert(strcmp(blind_get_effect_description(BLIND_TYPE_WALL), "Extra large score req") == 0);
    assert(strcmp(blind_get_effect_description(BLIND_TYPE_WATER), "No discards this round") == 0);
    assert(strcmp(blind_get_effect_description(BLIND_TYPE_CLUB), "All Club cards debuffed") == 0);
    assert(strcmp(blind_get_effect_description(BLIND_TYPE_HOOK), "Effect not implemented") == 0);
}

static void test_blind_round_resource_limits(void)
{
    assert(blind_get_discard_limit(BLIND_TYPE_SMALL, 4) == 4);
    assert(blind_get_discard_limit(BLIND_TYPE_WATER, 4) == 0);
    assert(blind_get_hand_limit(BLIND_TYPE_BIG, 4) == 4);
    assert(blind_get_hand_limit(BLIND_TYPE_NEEDLE, 4) == 1);
}

static void test_blind_suit_debuff_queries(void)
{
    Card club_card = make_card(CLUBS, CARD_ENHANCEMENT_NONE);
    Card heart_card = make_card(HEARTS, CARD_ENHANCEMENT_NONE);
    Card wild_card = make_card(DIAMONDS, CARD_ENHANCEMENT_WILD);

    assert(blind_get_debuffed_suit(BLIND_TYPE_SMALL) == UNDEFINED);
    assert(blind_get_debuffed_suit(BLIND_TYPE_CLUB) == CLUBS);
    assert(blind_get_debuffed_suit(BLIND_TYPE_GOAD) == SPADES);
    assert(blind_get_debuffed_suit(BLIND_TYPE_HEAD) == HEARTS);
    assert(blind_get_debuffed_suit(BLIND_TYPE_WINDOW) == DIAMONDS);

    assert(blind_card_is_debuffed(BLIND_TYPE_CLUB, &club_card));
    assert(!blind_card_is_debuffed(BLIND_TYPE_CLUB, &heart_card));
    assert(blind_card_is_debuffed(BLIND_TYPE_CLUB, &wild_card));
    assert(!blind_card_is_debuffed(BLIND_TYPE_SMALL, &club_card));
    assert(!blind_card_is_debuffed(BLIND_TYPE_CLUB, NULL));
}

static void test_blind_eye_unique_hands(void)
{
    // No hands played yet: any concrete hand type allowed.
    assert(blind_eye_allows(0, PAIR));
    assert(blind_eye_allows(0, FLUSH));
    // NONE is never a playable hand.
    assert(!blind_eye_allows(0, NONE));

    // After playing PAIR, PAIR is rejected, others allowed.
    uint16_t mask = (uint16_t)(1U << (unsigned)PAIR);
    assert(!blind_eye_allows(mask, PAIR));
    assert(blind_eye_allows(mask, FLUSH));

    // Orchestrator routes Eye correctly and ignores locked_hand_type.
    assert(blind_hand_type_is_allowed(BLIND_TYPE_EYE, FLUSH, mask, NONE));
    assert(!blind_hand_type_is_allowed(BLIND_TYPE_EYE, PAIR, mask, NONE));
    // Non-restriction blinds should always allow.
    assert(blind_hand_type_is_allowed(BLIND_TYPE_SMALL, PAIR, mask, NONE));
}

static void test_blind_mouth_single_hand_type(void)
{
    // Unlocked: any non-NONE hand allowed and would lock the round.
    assert(blind_mouth_allows(NONE, PAIR));
    assert(blind_mouth_allows(NONE, FLUSH));
    assert(!blind_mouth_allows(NONE, NONE));

    // Locked to PAIR: only PAIR allowed.
    assert(blind_mouth_allows(PAIR, PAIR));
    assert(!blind_mouth_allows(PAIR, FLUSH));

    // Orchestrator routes Mouth correctly.
    assert(blind_hand_type_is_allowed(BLIND_TYPE_MOUTH, PAIR, 0, PAIR));
    assert(!blind_hand_type_is_allowed(BLIND_TYPE_MOUTH, FLUSH, 0, PAIR));
    assert(blind_hand_type_is_allowed(BLIND_TYPE_MOUTH, FLUSH, 0, NONE));
}

static void test_blind_psychic_exact_cards(void)
{
    assert(blind_get_exact_cards_required(BLIND_TYPE_PSYCHIC) == 5);
    assert(blind_get_exact_cards_required(BLIND_TYPE_SMALL) == 0);

    assert(blind_psychic_allows(BLIND_TYPE_PSYCHIC, 5));
    assert(!blind_psychic_allows(BLIND_TYPE_PSYCHIC, 4));
    assert(!blind_psychic_allows(BLIND_TYPE_PSYCHIC, 1));
    assert(!blind_psychic_allows(BLIND_TYPE_PSYCHIC, 0));

    // Non-Psychic blinds always allow any card count.
    assert(blind_psychic_allows(BLIND_TYPE_SMALL, 1));
    assert(blind_psychic_allows(BLIND_TYPE_SMALL, 5));
}

static void test_invalid_blind_queries_fail_safe(void)
{
    enum BlindType invalid_type = BLIND_TYPE_MAX;

    assert(blind_get_requirement(invalid_type, 1) == 0);
    assert(blind_get_reward(invalid_type) == 0);
    assert(blind_get_display_name(invalid_type) == NULL);
    assert(blind_get_effect(invalid_type)->kind == BLIND_EFFECT_NONE);
    assert(blind_get_debuffed_suit(invalid_type) == UNDEFINED);
    assert(blind_get_hand_limit(invalid_type, 4) == 4);
    assert(blind_get_discard_limit(invalid_type, 4) == 4);
    assert(blind_get_exact_cards_required(invalid_type) == 0);
    // Invalid blind types should not impose hand restrictions.
    assert(blind_hand_type_is_allowed(invalid_type, PAIR, 0, NONE));
    assert(blind_psychic_allows(invalid_type, 1));
}

int main(void)
{
    test_blind_requirements_include_effect_multiplier();
    test_blind_effect_queries();
    test_blind_display_text();
    test_blind_round_resource_limits();
    test_blind_suit_debuff_queries();
    test_blind_eye_unique_hands();
    test_blind_mouth_single_hand_type();
    test_blind_psychic_exact_cards();
    test_invalid_blind_queries_fail_safe();
    return 0;
}
