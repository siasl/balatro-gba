#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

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

static void test_invalid_blind_queries_fail_safe(void)
{
    enum BlindType invalid_type = BLIND_TYPE_MAX;

    assert(blind_get_requirement(invalid_type, 1) == 0);
    assert(blind_get_reward(invalid_type) == 0);
    assert(blind_get_effect(invalid_type)->kind == BLIND_EFFECT_NONE);
    assert(blind_get_debuffed_suit(invalid_type) == UNDEFINED);
    assert(blind_get_hand_limit(invalid_type, 4) == 4);
    assert(blind_get_discard_limit(invalid_type, 4) == 4);
}

int main(void)
{
    test_blind_requirements_include_effect_multiplier();
    test_blind_effect_queries();
    test_blind_round_resource_limits();
    test_blind_suit_debuff_queries();
    test_invalid_blind_queries_fail_safe();
    return 0;
}
