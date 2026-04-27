# Generic Shop Items Spec

## Goal

Refactor the shop from hard-coded joker slots into a generic item system that can sell jokers, booster packs, vouchers, and consumables over time.

## Current State

Relevant files:

- `source/game.c`
- `include/game.h`
- `include/pack.h`

Current shop assumptions:

- `MAX_SHOP_JOKERS` is 2, plus one separate pack item area.
- `_shop_items_list` stores typed `ShopItem*` entries.
- Implemented item kinds are `SHOP_ITEM_JOKER` and `SHOP_ITEM_PACK`.
- Buffoon and Celestial Pack items reuse a preview joker sprite in a separate lower shop area, store `PackType`/`PackSize`, and draw a small text label until real pack art exists.
- Shop selection assumes one next-round button plus typed shop items.
- Reroll rerolls the current typed shop items and returns unbought joker/pack-preview IDs to availability.

Still pending:

- Voucher, consumable, playing-card, tarot, planet, and spectral shop item families.
- Item-family-specific art, descriptions, and tooltips.
- Weighted generation rules beyond the current two-joker plus separate Buffoon/Celestial Pack pass.

## Requirements

### Functional

- Represent shop items by type.
- Render item-specific sprite/text/price.
- Buy item-specific content.
- Reroll rerollable items.
- Preserve existing joker buy/sell behavior.
- Add room for packs and vouchers without another shop rewrite.

### Non-Functional

- Keep item actions explicit and cheap.
- Do not require all future item types to be implemented immediately.

## Proposed Data Model

Status: partially implemented. The current `ShopItem` is intentionally smaller than the long-term shape below, with `SHOP_ITEM_JOKER` and `SHOP_ITEM_PACK` implemented first.

```c
typedef enum ShopItemType
{
    SHOP_ITEM_NONE,
    SHOP_ITEM_JOKER,
    SHOP_ITEM_PACK,
    SHOP_ITEM_VOUCHER,
    SHOP_ITEM_CONSUMABLE,
    SHOP_ITEM_PLAYING_CARD,
} ShopItemType;

typedef struct ShopItem
{
    ShopItemType type;
    u8 price;
    bool sold;
    bool rerollable;
    SpriteObject* sprite_object;
    union
    {
        JokerObject* joker;
        PackInfo pack;
        VoucherType voucher;
        Consumable consumable;
        CardObject* card;
    };
} ShopItem;
```

Current typed shop item list:

```c
static List _shop_items_list;
```

## Shop API

```c
static void shop_item_destroy(ShopItem** item);
static void shop_item_render(ShopItem* item, int slot_idx);
static bool shop_item_can_buy(ShopItem* item);
static void shop_item_buy(ShopItem* item);
static void shop_item_return_to_pool(ShopItem* item);
static ShopItem* shop_item_generate(void);
```

Joker-specific availability remains in joker code initially.

## Generation Rules

First milestone:

- Generate two joker items exactly as today, but through `ShopItem`. Complete.

Second milestone:

- Add pack item support. Complete for a visible separate Buffoon/Celestial Pack area.

Third milestone:

- Add voucher slot.

Later:

- Weighted item generation by ante, voucher state, and pack rules.

## Selection Changes

Current shop rows:

- Owned jokers row.
- Top row: next round + shop jokers.
- Reroll row.

Keep this layout initially:

- Top row: next round + generic shop items.
- Shop item count replaces joker count.

Existing functions to adapt:

- `shop_top_row_get_size()`
- `shop_top_row_on_key_transit()`
- `shop_top_row_on_selection_changed()`
- `game_shop_create_items()`
- `game_shop_reroll()`
- `game_shop_on_exit()`

## Buying Behavior

Per type:

- Joker: move joker to owned list.
- Pack: deduct money and enter pack-open state.
- Voucher: apply voucher effect and mark unavailable for future shops.
- Consumable: add to consumable inventory or use immediately if no inventory exists.
- Playing card: add to deck/discard/hand according to later Standard Pack rules.

## Tests

Pure tests:

- Joker shop item buy preserves existing behavior.
- Reroll returns unbought jokers to availability.
- Sold item cannot be bought twice.
- Cannot buy unaffordable item.
- Cannot buy joker when joker slots are full.

Manual tests:

- Existing shop flow feels unchanged after refactor.
- Reroll and next-round still work.
- Selling owned jokers still works.

## Milestones

1. Introduce `ShopItem` wrapping existing joker items. Complete.
2. Replace shop joker list with shop item list. Complete.
3. Preserve current shop behavior. Complete for joker buy/sell/reroll/next-round flow.
4. Add pack item type. Complete for Buffoon Packs.
5. Add voucher item type. Pending.
6. Add consumable item type. Pending.
