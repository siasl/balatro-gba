#include "bitset.h"
#include "voucher.h"

#include <assert.h>
#include <stddef.h>

BITSET_DEFINE(test_owned, VOUCHER_MAX)

static int rng_zero(void)
{
    return 0;
}

static void test_registry_and_defaults(void)
{
    for (int i = 0; i < VOUCHER_MAX; i++)
    {
        const VoucherInfo* info = voucher_get_info((VoucherType)i);
        assert(info != NULL);
        assert(info->type == (VoucherType)i);
        assert(info->name != NULL);
        assert(info->effect_line_1 != NULL);
        assert(info->effect_line_2 != NULL);
        assert(info->price > 0);
    }

    assert(voucher_get_info((VoucherType)-1) == NULL);
    assert(voucher_get_info(VOUCHER_MAX) == NULL);
}

static void test_owned_voucher_blocks_repeats(void)
{
    bitset_clear(&test_owned);
    assert(voucher_is_shop_eligible(&test_owned, VOUCHER_CLEARANCE_SALE));
    assert(voucher_mark_owned(&test_owned, VOUCHER_CLEARANCE_SALE));
    assert(!voucher_mark_owned(&test_owned, VOUCHER_CLEARANCE_SALE));
    assert(!voucher_is_shop_eligible(&test_owned, VOUCHER_CLEARANCE_SALE));

    // Liquidation is disabled in the first pass, so it should never be eligible.
    assert(!voucher_is_shop_eligible(&test_owned, VOUCHER_LIQUIDATION));
}

static void test_pick_available_only_returns_eligible_voucher(void)
{
    bitset_clear(&test_owned);
    for (int i = 0; i < VOUCHER_MAX; i++)
    {
        if (i != VOUCHER_CLEARANCE_SALE)
        {
            voucher_mark_owned(&test_owned, (VoucherType)i);
        }
    }

    int picked = voucher_pick_available_id(&test_owned, rng_zero);
    assert(picked == VOUCHER_CLEARANCE_SALE);
}

static void test_effect_helpers_follow_first_pass_vouchers(void)
{
    RunModifiers mods;
    voucher_run_modifiers_init(&mods);

    voucher_apply_to_run_modifiers(&mods, VOUCHER_CLEARANCE_SALE);
    assert(voucher_get_effective_price(&mods, 4) == 3);

    voucher_apply_to_run_modifiers(&mods, VOUCHER_REROLL_SURPLUS);
    assert(voucher_get_effective_reroll_cost(&mods, 5) == 3);

    voucher_apply_to_run_modifiers(&mods, VOUCHER_GRABBER);
    voucher_apply_to_run_modifiers(&mods, VOUCHER_WASTEFUL);
    assert(voucher_get_effective_hand_count(&mods, 4) == 5);
    assert(voucher_get_effective_discard_count(&mods, 4) == 5);

    voucher_apply_to_run_modifiers(&mods, VOUCHER_SEED_MONEY);
    assert(voucher_get_effective_interest_cap(&mods) == 10);
    assert(voucher_get_effective_interest_per_5(&mods) == 1);
}

int main(void)
{
    test_registry_and_defaults();
    test_owned_voucher_blocks_repeats();
    test_pick_available_only_returns_eligible_voucher();
    test_effect_helpers_follow_first_pass_vouchers();
    return 0;
}
