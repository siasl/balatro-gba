# Booster Packs Spec

## Goal

Add booster packs as a new shop item flow. Packs are central to Balatro's between-round decisions and will later deliver jokers, planets, tarot, spectral cards, and playing-card manipulation.

## Current State

Relevant files:

- `source/game.c`
- `include/game.h`
- `include/pack.h`
- `source/pack.c`
- `source/joker.c`
- `source/joker_effects.c`

The shop now uses typed `ShopItem` wrappers. It shows two joker offer slots plus one separate visible Buffoon or Celestial Pack area. `GAME_STATE_PACK_OPEN` uses a dedicated pack-opening background with a skip button, then returns to the same shop visit without consuming the blind after the pack resolves.

Implemented pack families:

- Buffoon Packs generate distinct joker options, allow the configured number of picks, return unpicked jokers to availability, and preserve the existing Buffoon behavior.
- Celestial Packs generate distinct Planet card sprite options. Picking a Planet immediately upgrades its matching hand level; it does not create or store a consumable card.

Still pending:

- Arcana, Spectral, and Standard pack option generation.
- Pack-specific art, descriptions, and full tooltip UI.
- Consumable inventory.

## Requirements

### Functional

- Represent booster pack item types.
- Allow packs to appear in the shop.
- Let the player buy a pack.
- Transition from shop to a pack-opening state.
- Generate pack options.
- Let the player choose the allowed number of options.
- Return to shop after pack resolution.

### Non-Functional

- Build pack infrastructure generic enough for multiple pack families.
- Start with the pack type that needs the least new gameplay: Buffoon Pack.
- Avoid implementing all pack content in the first PR.

## Proposed Pack Types

```c
typedef enum PackType
{
    PACK_BUFFOON,
    PACK_CELESTIAL,
    PACK_ARCANA,
    PACK_SPECTRAL,
    PACK_STANDARD,
    PACK_MAX
} PackType;

typedef enum PackSize
{
    PACK_SIZE_NORMAL,
    PACK_SIZE_JUMBO,
    PACK_SIZE_MEGA
} PackSize;

typedef struct PackInfo
{
    PackType type;
    PackSize size;
    u8 options_count;
    u8 picks_allowed;
    u8 price;
} PackInfo;
```

Implemented packs:

- Buffoon Pack: generate joker options, choose one.
- Celestial Pack: generate distinct Planet card sprite options, choose the configured number, and immediately apply hand-level upgrades.

Later:

- Arcana Pack: generate tarot options.
- Standard Pack: generate playing cards.
- Spectral Pack: generate spectral options.

## New Game State

Add to `include/def_state_info_table.h`:

```c
DEF_STATE_INFO(GAME_STATE_PACK_OPEN, game_pack_open_on_init, game_pack_open_on_update, game_pack_open_on_exit)
```

Pack state data:

```c
static PackInfo current_pack;
static List pack_options;
static int pack_selection_idx;
static int pack_picks_remaining;
```

Option abstraction:

```c
typedef enum PackOptionType
{
    PACK_OPTION_JOKER,
    PACK_OPTION_PLANET,
    PACK_OPTION_TAROT,
    PACK_OPTION_SPECTRAL,
    PACK_OPTION_PLAYING_CARD
} PackOptionType;

typedef struct PackOption
{
    PackOptionType type;
    union
    {
        JokerObject* joker;
        PlanetType planet;
        TarotType tarot;
        CardObject* card;
        int spectral_id;
    };
} PackOption;
```

## Buffoon Pack First Implementation

Status: complete for the first playable pass.

When opened:

- Generate `options_count` available jokers.
- Render joker sprites in pack area.
- Show "pick 1" behavior.
- If selected:
  - Add joker to owned jokers if space is available.
  - Remove from availability.
  - Destroy unpicked options and return them to availability.
- If skipped:
  - Destroy all options and return them to availability.
  - Return to the same shop visit.

## Celestial Pack First Implementation

Status: complete for the smallest playable Planet-acquisition slice.

When opened:

- Generate `options_count` distinct Planets using `pack_pick_distinct_planets()`.
- Render options as Planet card sprites with selected Planet/hand text.
- Show pack name and remaining picks in the pack-open text area.
- If selected:
  - Immediately call the Planet upgrade helper for that Planet.
  - Remove that option from further picking.
  - Exit once `picks_allowed` choices have been used.
- If skipped:
  - Exit without changing hand levels.
  - Return to the same shop visit.

This slice intentionally does not add consumable slots, held Planet cards, or inventory persistence. Celestial Pack choices are a direct acquisition/use path.

## Shop Integration

Status: partially complete. The shop uses `_shop_items_list` and typed `ShopItem` wrappers for `SHOP_ITEM_JOKER` and `SHOP_ITEM_PACK`. Buffoon and Celestial Packs currently render in a separate lower shop area, reusing a preview joker sprite plus a small text label until real pack art/tooltips exist.

## UI Requirements

Minimum:

- Dedicated pack-open background/panel.
- Option row.
- Selection highlight.
- Pick controls plus visible skip button.
- Remaining picks display.

Do not require full card descriptions in first implementation.

## Tests

Pure tests:

- Pack option count and picks allowed are correct.
- Buffoon pack does not generate unavailable jokers.
- Celestial pack generates distinct Planet choices.
- Picking a Celestial Planet immediately upgrades only the matching hand.
- Picked joker moves to owned list.
- Unpicked jokers return to availability.
- Pack cannot add joker if owned joker slots are full.

Manual tests:

- Buy pack from shop.
- Open pack.
- Pick joker.
- Pick Planet and verify the hand level/chips/mult update.
- Use the visible skip button and verify the pack closes without taking an option.
- Return to shop without corrupting shop selection or sprites.

## Milestones

1. Add pack data structs. Complete.
2. Add pack-open game state. Complete.
3. Implement Buffoon Pack generation and option selection. Complete.
4. Integrate a pack item into the typed shop. Complete for a visible separate pack area.
5. Add Celestial Pack. Complete for Planet card sprite options with immediate Planet upgrades.
6. Add Arcana/Standard/Spectral after card modifiers and consumables exist.
