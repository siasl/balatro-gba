#ifndef VOUCHER_H
#define VOUCHER_H

#include "bitset.h"

#ifdef VOUCHER_HOST_TEST
#include <stdbool.h>
#include <stdint.h>
typedef uint8_t u8;
typedef int16_t s16;
#else
#include <tonc.h>
#endif

typedef enum VoucherType
{
    VOUCHER_OVERSTOCK,
    VOUCHER_CLEARANCE_SALE,
    VOUCHER_LIQUIDATION,
    VOUCHER_REROLL_SURPLUS,
    VOUCHER_REROLL_GLUT,
    VOUCHER_GRABBER,
    VOUCHER_NACHO_TONG,
    VOUCHER_WASTEFUL,
    VOUCHER_RECYCLOMANCY,
    VOUCHER_SEED_MONEY,
    VOUCHER_MONEY_TREE,
    VOUCHER_MAX
} VoucherType;

typedef enum VoucherEffectKind
{
    VOUCHER_EFFECT_NONE,
    VOUCHER_EFFECT_EXTRA_SHOP_SLOTS,
    VOUCHER_EFFECT_SHOP_PRICE_PERCENT,
    VOUCHER_EFFECT_REROLL_COST_DELTA,
    VOUCHER_EFFECT_EXTRA_HANDS,
    VOUCHER_EFFECT_EXTRA_DISCARDS,
    VOUCHER_EFFECT_INTEREST_CAP,
} VoucherEffectKind;

typedef struct VoucherInfo
{
    VoucherType type;
    const char* name;
    const char* effect_line_1;
    const char* effect_line_2;
    u8 price;
    u8 gfx_index;
    VoucherType requires;
    VoucherEffectKind effect_kind;
    s16 effect_value;
    bool enabled;
} VoucherInfo;

typedef struct RunModifiers
{
    s16 extra_shop_slots;
    s16 extra_consumable_slots;
    s16 extra_hands;
    s16 extra_discards;
    s16 hand_size_delta;
    s16 joker_slots_delta;
    s16 reroll_cost_delta;
    u8 interest_cap;
    u8 interest_per_5;
    u8 shop_price_percent;
} RunModifiers;

void voucher_run_modifiers_init(RunModifiers* mods);

const VoucherInfo* voucher_get_info(VoucherType type);
bool voucher_is_valid(VoucherType type);
const char* voucher_get_display_name(VoucherType type);
const char* voucher_get_effect_line_1(VoucherType type);
const char* voucher_get_effect_line_2(VoucherType type);

bool voucher_is_shop_eligible(const Bitset* owned, VoucherType type);
bool voucher_mark_owned(Bitset* owned, VoucherType type);
int voucher_pick_available_id(const Bitset* owned, int (*rng)(void));

void voucher_apply_to_run_modifiers(RunModifiers* mods, VoucherType type);
int voucher_get_effective_price(const RunModifiers* mods, int base_price);
int voucher_get_effective_reroll_cost(const RunModifiers* mods, int base_cost);
int voucher_get_effective_hand_count(const RunModifiers* mods, int base_hands);
int voucher_get_effective_discard_count(const RunModifiers* mods, int base_discards);
int voucher_get_effective_interest_cap(const RunModifiers* mods);
int voucher_get_effective_interest_per_5(const RunModifiers* mods);

#endif // VOUCHER_H
