# Vouchers Spec

## Goal

Add vouchers as persistent run upgrades purchased from the shop. Vouchers touch many systems, so they should be implemented after the generic shop and the affected systems exist.

## Dependencies

Recommended prerequisites:

- [Generic Shop Items](generic-shop-items.md)
- [Booster Packs](booster-packs.md)
- [Planet Cards and Hand Levels](planet-cards-and-hand-levels.md)
- [Playing Card Modifiers](playing-card-modifiers.md) for some voucher effects

## Requirements

### Functional

- Define voucher registry.
- Track purchased vouchers during a run.
- Generate voucher shop items.
- Apply voucher effects persistently.
- Prevent duplicate voucher purchases unless rules allow upgrade vouchers.

### Non-Functional

- Effects should be represented as run modifiers instead of scattered conditionals where possible.
- Voucher state should reset on new run.

## Proposed Data Model

```c
typedef enum VoucherType
{
    VOUCHER_OVERSTOCK,
    VOUCHER_CLEARANCE_SALE,
    VOUCHER_HONE,
    VOUCHER_REROLL_SURPLUS,
    VOUCHER_CRYSTAL_BALL,
    VOUCHER_TELESCOPE,
    VOUCHER_GRABBER,
    VOUCHER_WASTEFUL,
    VOUCHER_TAROT_MERCHANT,
    VOUCHER_PLANET_MERCHANT,
    VOUCHER_SEED_MONEY,
    VOUCHER_BLANK,
    VOUCHER_MAGIC_TRICK,
    VOUCHER_HIEROGLYPH,
    VOUCHER_DIRECTORS_CUT,
    VOUCHER_PAINT_BRUSH,
    VOUCHER_MAX
} VoucherType;

typedef struct VoucherInfo
{
    u8 price;
    VoucherType unlocks_after;
    void (*apply)(void);
} VoucherInfo;
```

Track run ownership:

```c
BITSET_DEFINE(_owned_vouchers_bitset, VOUCHER_MAX)
BITSET_DEFINE(_available_vouchers_bitset, VOUCHER_MAX)
```

## Run Modifier Model

Add a central run modifier struct:

```c
typedef struct RunModifiers
{
    s8 extra_shop_slots;
    s8 extra_consumable_slots;
    s8 extra_hands;
    s8 extra_discards;
    s8 hand_size_delta;
    s8 joker_slots_delta;
    s8 reroll_cost_delta;
    u8 interest_cap;
    u8 interest_per_5;
    u8 planet_shop_weight_bonus;
    u8 tarot_shop_weight_bonus;
    bool playing_cards_in_shop;
    bool first_discard_free;
} RunModifiers;
```

Initialize from base values at run start and mutate when vouchers are purchased.

## First Voucher Set

Start with vouchers that affect existing systems:

- Grabber: +1 hand.
- Wasteful: +1 discard.
- Overstock: +1 shop slot, after generic shop exists.
- Clearance Sale: reduce shop prices.
- Reroll Surplus: lower reroll cost.
- Seed Money: increase interest cap.
- Crystal Ball: +1 consumable slot, after consumables exist.

Delay:

- Planet/Tarot merchant until those shop item types exist.
- Magic Trick until playing cards can appear in shop.
- Director's Cut until boss reroll exists.
- Hieroglyph/Petroglyph until ante/run progression rules are ready.

## Integration Points

- `max_hands`, `max_discards`, `hand_size`, `MAX_INTEREST`, and reroll cost should read from run modifiers.
- Shop generation should use voucher-owned state.
- New run should clear voucher ownership and reset modifiers.

## Tests

Pure tests:

- Buying voucher sets owned bit.
- Duplicate voucher is not generated.
- Grabber modifies max hands.
- Wasteful modifies max discards.
- Reroll Surplus changes reroll cost floor.
- Seed Money changes interest cap.

Manual tests:

- Voucher appears in shop.
- Buying voucher applies immediately.
- Voucher effect persists across future blinds in same run.
- Voucher state clears after game over/new run.

## Milestones

1. Add voucher enum/registry/bitsets.
2. Add `RunModifiers`.
3. Wire existing hand/discard/interest/reroll values through modifiers.
4. Add voucher shop item.
5. Implement first simple vouchers.
6. Add upgrade voucher chains later.

