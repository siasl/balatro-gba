#include "voucher.h"

#include <stddef.h>

static const VoucherInfo s_voucher_infos[VOUCHER_MAX] = {
    [VOUCHER_OVERSTOCK] = {
        VOUCHER_OVERSTOCK, "Overstock", "+1 shop slot", "Pending", 10, 0, VOUCHER_MAX,
        VOUCHER_EFFECT_EXTRA_SHOP_SLOTS, 1, false
    },
    [VOUCHER_CLEARANCE_SALE] = {
        VOUCHER_CLEARANCE_SALE, "Clearance Sale", "Shop prices cost", "25% less", 10, 1,
        VOUCHER_MAX, VOUCHER_EFFECT_SHOP_PRICE_PERCENT, 75, true
    },
    [VOUCHER_LIQUIDATION] = {
        VOUCHER_LIQUIDATION, "Liquidation", "Shop prices cost", "50% less", 10, 2,
        VOUCHER_CLEARANCE_SALE, VOUCHER_EFFECT_SHOP_PRICE_PERCENT, 50, false
    },
    [VOUCHER_REROLL_SURPLUS] = {
        VOUCHER_REROLL_SURPLUS, "Reroll Surplus", "Reroll costs", "2 less", 10, 3,
        VOUCHER_MAX, VOUCHER_EFFECT_REROLL_COST_DELTA, -2, true
    },
    [VOUCHER_REROLL_GLUT] = {
        VOUCHER_REROLL_GLUT, "Reroll Glut", "Reroll costs", "2 less again", 10, 4,
        VOUCHER_REROLL_SURPLUS, VOUCHER_EFFECT_REROLL_COST_DELTA, -2, false
    },
    [VOUCHER_GRABBER] = {
        VOUCHER_GRABBER, "Grabber", "+1 hand", "each round", 10, 5, VOUCHER_MAX,
        VOUCHER_EFFECT_EXTRA_HANDS, 1, true
    },
    [VOUCHER_NACHO_TONG] = {
        VOUCHER_NACHO_TONG, "Nacho Tong", "+1 additional hand", "each round", 10, 6,
        VOUCHER_GRABBER, VOUCHER_EFFECT_EXTRA_HANDS, 1, false
    },
    [VOUCHER_WASTEFUL] = {
        VOUCHER_WASTEFUL, "Wasteful", "+1 discard", "each round", 10, 7, VOUCHER_MAX,
        VOUCHER_EFFECT_EXTRA_DISCARDS, 1, true
    },
    [VOUCHER_RECYCLOMANCY] = {
        VOUCHER_RECYCLOMANCY, "Recyclomancy", "+1 additional discard", "each round", 10, 8,
        VOUCHER_WASTEFUL, VOUCHER_EFFECT_EXTRA_DISCARDS, 1, false
    },
    [VOUCHER_SEED_MONEY] = {
        VOUCHER_SEED_MONEY, "Seed Money", "Interest cap is", "$10", 10, 9, VOUCHER_MAX,
        VOUCHER_EFFECT_INTEREST_CAP, 10, true
    },
    [VOUCHER_MONEY_TREE] = {
        VOUCHER_MONEY_TREE, "Money Tree", "Interest cap is", "$20", 10, 10,
        VOUCHER_SEED_MONEY, VOUCHER_EFFECT_INTEREST_CAP, 20, false
    },
};

bool voucher_is_valid(VoucherType type);

void voucher_run_modifiers_init(RunModifiers* mods)
{
    if (mods == NULL)
    {
        return;
    }

    mods->extra_shop_slots = 0;
    mods->extra_consumable_slots = 0;
    mods->extra_hands = 0;
    mods->extra_discards = 0;
    mods->hand_size_delta = 0;
    mods->joker_slots_delta = 0;
    mods->reroll_cost_delta = 0;
    mods->interest_cap = 5;
    mods->interest_per_5 = 1;
    mods->shop_price_percent = 100;
}

const VoucherInfo* voucher_get_info(VoucherType type)
{
    return voucher_is_valid(type) ? &s_voucher_infos[type] : NULL;
}

bool voucher_is_valid(VoucherType type)
{
    return type >= 0 && type < VOUCHER_MAX;
}

const char* voucher_get_display_name(VoucherType type)
{
    const VoucherInfo* info = voucher_get_info(type);
    return info != NULL ? info->name : NULL;
}

const char* voucher_get_effect_line_1(VoucherType type)
{
    const VoucherInfo* info = voucher_get_info(type);
    return info != NULL ? info->effect_line_1 : NULL;
}

const char* voucher_get_effect_line_2(VoucherType type)
{
    const VoucherInfo* info = voucher_get_info(type);
    return info != NULL ? info->effect_line_2 : NULL;
}

bool voucher_is_shop_eligible(const Bitset* owned, VoucherType type)
{
    const VoucherInfo* info = voucher_get_info(type);
    if (info == NULL || !info->enabled)
    {
        return false;
    }

    if (owned == NULL)
    {
        return true;
    }

    if (bitset_get_idx((Bitset*)owned, type))
    {
        return false;
    }

    return info->requires == VOUCHER_MAX || bitset_get_idx((Bitset*)owned, info->requires);
}

bool voucher_mark_owned(Bitset* owned, VoucherType type)
{
    if (owned == NULL || !voucher_is_valid(type))
    {
        return false;
    }

    if (bitset_get_idx(owned, type))
    {
        return false;
    }

    bitset_set_idx(owned, type, true);
    return true;
}

int voucher_pick_available_id(const Bitset* owned, int (*rng)(void))
{
    if (rng == NULL)
    {
        return -1;
    }

    VoucherType eligible[VOUCHER_MAX];
    int count = 0;
    for (int i = 0; i < VOUCHER_MAX; i++)
    {
        if (voucher_is_shop_eligible(owned, (VoucherType)i))
        {
            eligible[count++] = (VoucherType)i;
        }
    }

    if (count == 0)
    {
        return -1;
    }

    return eligible[rng() % count];
}

void voucher_apply_to_run_modifiers(RunModifiers* mods, VoucherType type)
{
    const VoucherInfo* info = voucher_get_info(type);
    if (mods == NULL || info == NULL || !info->enabled)
    {
        return;
    }

    switch (info->effect_kind)
    {
        case VOUCHER_EFFECT_EXTRA_SHOP_SLOTS:
            mods->extra_shop_slots += info->effect_value;
            break;
        case VOUCHER_EFFECT_SHOP_PRICE_PERCENT:
            if (info->effect_value < mods->shop_price_percent)
            {
                mods->shop_price_percent = (u8)info->effect_value;
            }
            break;
        case VOUCHER_EFFECT_REROLL_COST_DELTA:
            mods->reroll_cost_delta += info->effect_value;
            break;
        case VOUCHER_EFFECT_EXTRA_HANDS:
            mods->extra_hands += info->effect_value;
            break;
        case VOUCHER_EFFECT_EXTRA_DISCARDS:
            mods->extra_discards += info->effect_value;
            break;
        case VOUCHER_EFFECT_INTEREST_CAP:
            if (info->effect_value > mods->interest_cap)
            {
                mods->interest_cap = (u8)info->effect_value;
            }
            break;
        case VOUCHER_EFFECT_NONE:
        default:
            break;
    }
}

int voucher_get_effective_price(const RunModifiers* mods, int base_price)
{
    int percent = mods != NULL ? mods->shop_price_percent : 100;
    if (base_price < 0)
    {
        base_price = 0;
    }
    int price = (base_price * percent) / 100;
    return price < 0 ? 0 : price;
}

int voucher_get_effective_reroll_cost(const RunModifiers* mods, int base_cost)
{
    int delta = mods != NULL ? mods->reroll_cost_delta : 0;
    int cost = base_cost + delta;
    return cost < 0 ? 0 : cost;
}

int voucher_get_effective_hand_count(const RunModifiers* mods, int base_hands)
{
    int delta = mods != NULL ? mods->extra_hands : 0;
    int hands = base_hands + delta;
    return hands < 0 ? 0 : hands;
}

int voucher_get_effective_discard_count(const RunModifiers* mods, int base_discards)
{
    int delta = mods != NULL ? mods->extra_discards : 0;
    int discards = base_discards + delta;
    return discards < 0 ? 0 : discards;
}

int voucher_get_effective_interest_cap(const RunModifiers* mods)
{
    return mods != NULL ? mods->interest_cap : 5;
}

int voucher_get_effective_interest_per_5(const RunModifiers* mods)
{
    return mods != NULL ? mods->interest_per_5 : 1;
}
