#include "bitset.h"
#include "pack.h"

#include <assert.h>
#include <stdio.h>

BITSET_DEFINE(test_avail, 256)

static int s_rng_counter = 0;

static int rng_seq(void)
{
    // Deterministic counter; pack helper takes the modulus internally.
    return s_rng_counter++;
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

static void test_unimplemented_pack_returns_null(void)
{
    assert(pack_get_info(PACK_ARCANA, PACK_SIZE_NORMAL) == NULL);
    assert(pack_get_info(PACK_SPECTRAL, PACK_SIZE_NORMAL) == NULL);
    assert(pack_get_info(PACK_STANDARD, PACK_SIZE_NORMAL) == NULL);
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

int main(void)
{
    test_buffoon_normal_info();
    test_buffoon_jumbo_and_mega_info();
    test_celestial_info();
    test_celestial_display_names();
    test_unimplemented_pack_returns_null();
    test_pick_distinct_joker_ids_returns_distinct_avail();
    test_pick_distinct_joker_ids_caps_at_available_count();
    test_pick_distinct_joker_ids_handles_empty();
    test_pick_distinct_planets_returns_distinct_valid_planets();
    test_pick_distinct_planets_caps_at_planet_count();
    test_pick_distinct_planets_handles_empty_request();
    printf("All pack tests passed.\n");
    return 0;
}
