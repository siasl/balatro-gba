#include "bitset.h"
#include "pack.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

BITSET_DEFINE(test_avail, 256)

static int s_rng_counter = 0;
static const int* s_rng_script = NULL;
static int s_rng_script_len = 0;

static int rng_seq(void)
{
    // Deterministic counter; pack helper takes the modulus internally.
    return s_rng_counter++;
}

static int rng_zero(void)
{
    return 0;
}

static int rng_script(void)
{
    assert(s_rng_script != NULL);
    assert(s_rng_counter < s_rng_script_len);
    return s_rng_script[s_rng_counter++];
}

static void set_rng_script(const int* script, int len)
{
    s_rng_script = script;
    s_rng_script_len = len;
    s_rng_counter = 0;
}

static void test_buffoon_normal_info(void)
{
    const PackInfo* info = pack_get_info(PACK_BUFFOON, PACK_SIZE_NORMAL);
    assert(info != NULL);
    assert(info->type == PACK_BUFFOON);
    assert(info->size == PACK_SIZE_NORMAL);
    assert(info->options_count == 2);
    assert(info->picks_allowed == 1);
    assert(info->price == 4);
}

static void test_buffoon_jumbo_and_mega_info(void)
{
    const PackInfo* jumbo = pack_get_info(PACK_BUFFOON, PACK_SIZE_JUMBO);
    assert(jumbo != NULL);
    assert(jumbo->options_count == 4);
    assert(jumbo->picks_allowed == 1);

    const PackInfo* mega = pack_get_info(PACK_BUFFOON, PACK_SIZE_MEGA);
    assert(mega != NULL);
    assert(mega->options_count == 4);
    assert(mega->picks_allowed == 2);
}

static void test_celestial_info(void)
{
    const PackInfo* normal = pack_get_info(PACK_CELESTIAL, PACK_SIZE_NORMAL);
    assert(normal != NULL);
    assert(normal->type == PACK_CELESTIAL);
    assert(normal->size == PACK_SIZE_NORMAL);
    assert(normal->options_count == 3);
    assert(normal->picks_allowed == 1);
    assert(normal->price == 4);

    const PackInfo* jumbo = pack_get_info(PACK_CELESTIAL, PACK_SIZE_JUMBO);
    assert(jumbo != NULL);
    assert(jumbo->options_count == 5);
    assert(jumbo->picks_allowed == 1);
    assert(jumbo->price == 6);

    const PackInfo* mega = pack_get_info(PACK_CELESTIAL, PACK_SIZE_MEGA);
    assert(mega != NULL);
    assert(mega->options_count == 5);
    assert(mega->picks_allowed == 2);
    assert(mega->price == 8);
}

static void test_celestial_display_names(void)
{
    assert(pack_get_display_name(PACK_CELESTIAL, PACK_SIZE_NORMAL) != NULL);
    assert(pack_get_display_name(PACK_CELESTIAL, PACK_SIZE_JUMBO) != NULL);
    assert(pack_get_display_name(PACK_CELESTIAL, PACK_SIZE_MEGA) != NULL);
}

static void test_arcana_info(void)
{
    const PackInfo* normal = pack_get_info(PACK_ARCANA, PACK_SIZE_NORMAL);
    assert(normal != NULL);
    assert(normal->type == PACK_ARCANA);
    assert(normal->size == PACK_SIZE_NORMAL);
    assert(normal->options_count == 3);
    assert(normal->picks_allowed == 1);
    assert(normal->price == 4);

    const PackInfo* jumbo = pack_get_info(PACK_ARCANA, PACK_SIZE_JUMBO);
    assert(jumbo != NULL);
    assert(jumbo->options_count == 5);
    assert(jumbo->picks_allowed == 1);
    assert(jumbo->price == 6);

    const PackInfo* mega = pack_get_info(PACK_ARCANA, PACK_SIZE_MEGA);
    assert(mega != NULL);
    assert(mega->options_count == 5);
    assert(mega->picks_allowed == 2);
    assert(mega->price == 8);
}

static void test_arcana_display_names(void)
{
    assert(pack_get_display_name(PACK_ARCANA, PACK_SIZE_NORMAL) != NULL);
    assert(pack_get_display_name(PACK_ARCANA, PACK_SIZE_JUMBO) != NULL);
    assert(pack_get_display_name(PACK_ARCANA, PACK_SIZE_MEGA) != NULL);
}

static void test_standard_info(void)
{
    const PackInfo* normal = pack_get_info(PACK_STANDARD, PACK_SIZE_NORMAL);
    assert(normal != NULL);
    assert(normal->type == PACK_STANDARD);
    assert(normal->size == PACK_SIZE_NORMAL);
    assert(normal->options_count == 3);
    assert(normal->picks_allowed == 1);
    assert(normal->price == 4);

    const PackInfo* jumbo = pack_get_info(PACK_STANDARD, PACK_SIZE_JUMBO);
    assert(jumbo != NULL);
    assert(jumbo->options_count == 5);
    assert(jumbo->picks_allowed == 1);
    assert(jumbo->price == 6);

    const PackInfo* mega = pack_get_info(PACK_STANDARD, PACK_SIZE_MEGA);
    assert(mega != NULL);
    assert(mega->options_count == 5);
    assert(mega->picks_allowed == 2);
    assert(mega->price == 8);
}

static void test_standard_display_names(void)
{
    assert(strcmp(pack_get_display_name(PACK_STANDARD, PACK_SIZE_NORMAL), "Standard Pack") == 0);
    assert(strcmp(pack_get_display_name(PACK_STANDARD, PACK_SIZE_JUMBO), "Jumbo Standard") == 0);
    assert(strcmp(pack_get_display_name(PACK_STANDARD, PACK_SIZE_MEGA), "Mega Standard") == 0);
}

static void test_unimplemented_pack_returns_null(void)
{
    assert(pack_get_info(PACK_SPECTRAL, PACK_SIZE_NORMAL) == NULL);
}

static void test_initial_tarot_info(void)
{
    const TarotInfo* empress = tarot_get_info(TAROT_EMPRESS);
    assert(empress != NULL);
    assert(empress->enabled);
    assert(empress->can_use_in_pack);
    assert(empress->min_targets == 1);
    assert(empress->max_targets == 2);
    assert(empress->target_enhancement == CARD_ENHANCEMENT_MULT);
    assert(tarot_get_target_enhancement(TAROT_EMPRESS) == CARD_ENHANCEMENT_MULT);

    const TarotInfo* hierophant = tarot_get_info(TAROT_HIEROPHANT);
    assert(hierophant != NULL);
    assert(hierophant->enabled);
    assert(hierophant->min_targets == 1);
    assert(hierophant->max_targets == 2);
    assert(hierophant->target_enhancement == CARD_ENHANCEMENT_BONUS);

    const TarotInfo* lovers = tarot_get_info(TAROT_LOVERS);
    assert(lovers != NULL);
    assert(lovers->enabled);
    assert(lovers->min_targets == 1);
    assert(lovers->max_targets == 1);
    assert(lovers->target_enhancement == CARD_ENHANCEMENT_WILD);

    const TarotInfo* chariot = tarot_get_info(TAROT_CHARIOT);
    assert(chariot != NULL);
    assert(chariot->enabled);
    assert(chariot->target_enhancement == CARD_ENHANCEMENT_STEEL);

    const TarotInfo* devil = tarot_get_info(TAROT_DEVIL);
    assert(devil != NULL);
    assert(devil->enabled);
    assert(devil->target_enhancement == CARD_ENHANCEMENT_GOLD);
}

static void test_tarot_display_names(void)
{
    assert(tarot_get_display_name(TAROT_FOOL) != NULL);
    assert(tarot_get_display_name(TAROT_HIGH_PRIESTESS) != NULL);
    assert(tarot_get_display_name(TAROT_EMPRESS) != NULL);
    assert(tarot_get_display_name(TAROT_WHEEL_OF_FORTUNE) != NULL);
    assert(tarot_get_display_name(TAROT_JUDGEMENT) != NULL);
}

static void test_justice_is_disabled(void)
{
    const TarotInfo* justice = tarot_get_info(TAROT_JUSTICE);
    assert(justice != NULL);
    assert(!justice->enabled);
    assert(!justice->can_use_in_pack);
    assert(justice->target_enhancement == CARD_ENHANCEMENT_GLASS);
    assert(!tarot_validate_target_count(TAROT_JUSTICE, 1));
}

static void test_pick_distinct_joker_ids_returns_distinct_avail(void)
{
    bitset_clear(&test_avail);
    int avail_ids[] = {1, 3, 5, 7, 11, 13, 17};
    int avail_n = (int)(sizeof(avail_ids) / sizeof(avail_ids[0]));
    for (int i = 0; i < avail_n; i++)
    {
        bitset_set_idx(&test_avail, avail_ids[i], true);
    }

    s_rng_counter = 0;
    int picked[5] = {0};
    int got = pack_pick_distinct_joker_ids(&test_avail, 64, 5, picked, rng_seq);
    assert(got == 5);

    // All distinct.
    for (int i = 0; i < got; i++)
    {
        for (int j = i + 1; j < got; j++)
        {
            assert(picked[i] != picked[j]);
        }
        // All from the available pool.
        bool found = false;
        for (int k = 0; k < avail_n; k++)
        {
            if (avail_ids[k] == picked[i])
            {
                found = true;
                break;
            }
        }
        assert(found);
        // The helper must NOT mutate the availability bitset.
        assert(bitset_get_idx(&test_avail, picked[i]));
    }
}

static void test_pick_distinct_joker_ids_caps_at_available_count(void)
{
    bitset_clear(&test_avail);
    bitset_set_idx(&test_avail, 2, true);
    bitset_set_idx(&test_avail, 4, true);

    s_rng_counter = 0;
    int picked[5] = {-1, -1, -1, -1, -1};
    int got = pack_pick_distinct_joker_ids(&test_avail, 64, 5, picked, rng_seq);
    assert(got == 2);
    assert((picked[0] == 2 || picked[0] == 4));
    assert((picked[1] == 2 || picked[1] == 4));
    assert(picked[0] != picked[1]);
}

static void test_pick_distinct_joker_ids_handles_empty(void)
{
    bitset_clear(&test_avail);
    int picked[2] = {-1, -1};
    s_rng_counter = 0;
    int got = pack_pick_distinct_joker_ids(&test_avail, 64, 2, picked, rng_seq);
    assert(got == 0);
}

static void test_pick_distinct_planets_returns_distinct_valid_planets(void)
{
    s_rng_counter = 0;
    PlanetType picked[5] = {PLANET_MAX};
    int got = pack_pick_distinct_planets(5, picked, rng_seq);
    assert(got == 5);

    for (int i = 0; i < got; i++)
    {
        assert(picked[i] >= PLANET_PLUTO);
        assert(picked[i] < PLANET_MAX);

        for (int j = i + 1; j < got; j++)
        {
            assert(picked[i] != picked[j]);
        }
    }
}

static void test_pick_distinct_planets_caps_at_planet_count(void)
{
    s_rng_counter = 0;
    PlanetType picked[PLANET_MAX + 2];
    for (int i = 0; i < PLANET_MAX + 2; i++)
    {
        picked[i] = PLANET_MAX;
    }

    int got = pack_pick_distinct_planets(PLANET_MAX + 2, picked, rng_seq);
    assert(got == PLANET_MAX);
    assert(picked[PLANET_MAX] == PLANET_MAX);
    assert(picked[PLANET_MAX + 1] == PLANET_MAX);

    for (int i = 0; i < got; i++)
    {
        for (int j = i + 1; j < got; j++)
        {
            assert(picked[i] != picked[j]);
        }
    }
}

static void test_pick_distinct_planets_handles_empty_request(void)
{
    PlanetType picked[1] = {PLANET_MAX};
    s_rng_counter = 0;
    int got = pack_pick_distinct_planets(0, picked, rng_seq);
    assert(got == 0);
    assert(picked[0] == PLANET_MAX);
}

static void test_pick_distinct_tarots_returns_enabled_pack_usable_tarots(void)
{
    s_rng_counter = 0;
    TarotType picked[5] = {TAROT_MAX};
    int got = pack_pick_distinct_tarots(5, picked, rng_seq);
    assert(got == 5);

    for (int i = 0; i < got; i++)
    {
        const TarotInfo* info = tarot_get_info(picked[i]);
        assert(info != NULL);
        assert(info->enabled);
        assert(info->can_use_in_pack);
        assert(picked[i] != TAROT_JUSTICE);

        for (int j = i + 1; j < got; j++)
        {
            assert(picked[i] != picked[j]);
        }
    }
}

static void test_pick_distinct_tarots_caps_at_enabled_count(void)
{
    s_rng_counter = 0;
    TarotType picked[7];
    for (int i = 0; i < 7; i++)
    {
        picked[i] = TAROT_MAX;
    }

    int got = pack_pick_distinct_tarots(7, picked, rng_seq);
    assert(got == 5);
    assert(picked[5] == TAROT_MAX);
    assert(picked[6] == TAROT_MAX);
}

static void test_tarot_target_count_validation(void)
{
    assert(!tarot_validate_target_count(TAROT_EMPRESS, 0));
    assert(tarot_validate_target_count(TAROT_EMPRESS, 1));
    assert(tarot_validate_target_count(TAROT_EMPRESS, 2));
    assert(!tarot_validate_target_count(TAROT_EMPRESS, 3));

    assert(!tarot_validate_target_count(TAROT_LOVERS, 0));
    assert(tarot_validate_target_count(TAROT_LOVERS, 1));
    assert(!tarot_validate_target_count(TAROT_LOVERS, 2));

    assert(!tarot_validate_target_count(TAROT_FOOL, 0));
}

static void test_generate_standard_cards_returns_valid_suit_rank(void)
{
    PackStandardCard cards[PACK_STANDARD_MAX_OPTIONS] = {0};
    s_rng_counter = 0;
    int got = pack_generate_standard_card_options(PACK_STANDARD_MAX_OPTIONS, cards, rng_seq);
    assert(got == PACK_STANDARD_MAX_OPTIONS);

    for (int i = 0; i < got; i++)
    {
        assert(cards[i].suit < PACK_STANDARD_NUM_SUITS);
        assert(cards[i].rank < PACK_STANDARD_NUM_RANKS);
        assert(cards[i].enhancement >= CARD_ENHANCEMENT_NONE);
        assert(cards[i].enhancement <= CARD_ENHANCEMENT_LUCKY);
        assert(cards[i].edition >= CARD_EDITION_NONE);
        assert(cards[i].edition <= CARD_EDITION_POLYCHROME);
        assert(cards[i].seal >= CARD_SEAL_NONE);
        assert(cards[i].seal <= CARD_SEAL_PURPLE);
    }
}

static void test_generate_standard_cards_caps_at_max_options(void)
{
    PackStandardCard cards[PACK_STANDARD_MAX_OPTIONS + 2];
    for (int i = 0; i < PACK_STANDARD_MAX_OPTIONS + 2; i++)
    {
        cards[i].suit = 99;
        cards[i].rank = 99;
        cards[i].enhancement = CARD_ENHANCEMENT_LUCKY;
        cards[i].edition = CARD_EDITION_POLYCHROME;
        cards[i].seal = CARD_SEAL_PURPLE;
    }

    s_rng_counter = 0;
    int got = pack_generate_standard_card_options(PACK_STANDARD_MAX_OPTIONS + 2, cards, rng_seq);
    assert(got == PACK_STANDARD_MAX_OPTIONS);
    assert(cards[PACK_STANDARD_MAX_OPTIONS].suit == 99);
    assert(cards[PACK_STANDARD_MAX_OPTIONS].rank == 99);
    assert(cards[PACK_STANDARD_MAX_OPTIONS + 1].suit == 99);
    assert(cards[PACK_STANDARD_MAX_OPTIONS + 1].rank == 99);
}

static void test_generate_standard_cards_handles_empty_request(void)
{
    PackStandardCard card = {99, 99};
    int got = pack_generate_standard_card_options(0, &card, rng_seq);
    assert(got == 0);
    assert(card.suit == 99);
    assert(card.rank == 99);
}

static void test_generate_standard_cards_allows_duplicates(void)
{
    PackStandardCard cards[3] = {0};
    int got = pack_generate_standard_card_options(3, cards, rng_zero);
    assert(got == 3);

    for (int i = 0; i < got; i++)
    {
        assert(cards[i].suit == 0);
        assert(cards[i].rank == 0);
    }
}

static void test_generate_standard_cards_applies_modifier_rates(void)
{
    PackStandardCard card = {0};
    int script[] = {
        2, 12, 0, 4, 0, 0, 0,
    };
    set_rng_script(script, (int)(sizeof(script) / sizeof(script[0])));

    int got = pack_generate_standard_card_options(1, &card, rng_script);
    assert(got == 1);
    assert(card.suit == 2);
    assert(card.rank == 12);
    assert(card.enhancement == CARD_ENHANCEMENT_STEEL);
    assert(card.edition == CARD_EDITION_POLYCHROME);
    assert(card.seal == CARD_SEAL_GOLD);
}

static void test_generate_standard_cards_can_roll_plain_card(void)
{
    PackStandardCard card = {0};
    int script[] = {
        1, 8, PACK_STANDARD_ENHANCEMENT_RATE, 80, PACK_STANDARD_SEAL_RATE,
    };
    set_rng_script(script, (int)(sizeof(script) / sizeof(script[0])));

    int got = pack_generate_standard_card_options(1, &card, rng_script);
    assert(got == 1);
    assert(card.suit == 1);
    assert(card.rank == 8);
    assert(card.enhancement == CARD_ENHANCEMENT_NONE);
    assert(card.edition == CARD_EDITION_NONE);
    assert(card.seal == CARD_SEAL_NONE);
}

static void test_generate_standard_cards_edition_thresholds(void)
{
    PackStandardCard cards[4] = {0};
    int script[] = {
        0, 0, 999, 0, 999,
        0, 0, 999, PACK_STANDARD_EDITION_POLYCHROME_RATE, 999,
        0, 0, 999,
        PACK_STANDARD_EDITION_POLYCHROME_RATE + PACK_STANDARD_EDITION_HOLOGRAPHIC_RATE,
        999,
        0, 0, 999,
        PACK_STANDARD_EDITION_POLYCHROME_RATE + PACK_STANDARD_EDITION_HOLOGRAPHIC_RATE +
            PACK_STANDARD_EDITION_FOIL_RATE,
        999,
    };
    set_rng_script(script, (int)(sizeof(script) / sizeof(script[0])));

    int got = pack_generate_standard_card_options(4, cards, rng_script);
    assert(got == 4);
    assert(cards[0].edition == CARD_EDITION_POLYCHROME);
    assert(cards[1].edition == CARD_EDITION_HOLOGRAPHIC);
    assert(cards[2].edition == CARD_EDITION_FOIL);
    assert(cards[3].edition == CARD_EDITION_NONE);
}

int main(void)
{
    test_buffoon_normal_info();
    test_buffoon_jumbo_and_mega_info();
    test_celestial_info();
    test_celestial_display_names();
    test_arcana_info();
    test_arcana_display_names();
    test_standard_info();
    test_standard_display_names();
    test_unimplemented_pack_returns_null();
    test_initial_tarot_info();
    test_tarot_display_names();
    test_justice_is_disabled();
    test_pick_distinct_joker_ids_returns_distinct_avail();
    test_pick_distinct_joker_ids_caps_at_available_count();
    test_pick_distinct_joker_ids_handles_empty();
    test_pick_distinct_planets_returns_distinct_valid_planets();
    test_pick_distinct_planets_caps_at_planet_count();
    test_pick_distinct_planets_handles_empty_request();
    test_pick_distinct_tarots_returns_enabled_pack_usable_tarots();
    test_pick_distinct_tarots_caps_at_enabled_count();
    test_tarot_target_count_validation();
    test_generate_standard_cards_returns_valid_suit_rank();
    test_generate_standard_cards_caps_at_max_options();
    test_generate_standard_cards_handles_empty_request();
    test_generate_standard_cards_allows_duplicates();
    test_generate_standard_cards_applies_modifier_rates();
    test_generate_standard_cards_can_roll_plain_card();
    test_generate_standard_cards_edition_thresholds();
    printf("All pack tests passed.\n");
    return 0;
}
