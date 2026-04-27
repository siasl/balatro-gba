# Booster Packs Spec

## Goal

Add booster packs as a new shop item flow. Packs are central to Balatro's between-round decisions and will later deliver jokers, planets, tarot, spectral cards, and playing-card manipulation.

## Current State

Relevant files:

- `source/game.c`
- `include/game.h`
- `source/joker.c`
- `source/joker_effects.c`

The shop currently creates up to `MAX_SHOP_JOKERS` joker objects directly. There is no generic shop item, pack state, consumable UI, or pack-opening flow.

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

Recommended first pack:

- Buffoon Pack: generate joker options, choose one.

Later:

- Celestial Pack: generate planet options.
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

## Shop Integration

This spec depends on or should be coordinated with [Generic Shop Items](generic-shop-items.md).

Minimum transitional approach:

- Keep joker shop slots.
- Add a separate pack slot in the shop state.

Preferred approach:

- Implement generic shop items first, then add pack item behavior.

## UI Requirements

Minimum:

- Pack background/panel.
- Option row.
- Selection highlight.
- Pick/skip controls.
- Remaining picks display.

Do not require full card descriptions in first implementation.

## Tests

Pure tests:

- Pack option count and picks allowed are correct.
- Buffoon pack does not generate unavailable jokers.
- Picked joker moves to owned list.
- Unpicked jokers return to availability.
- Pack cannot add joker if owned joker slots are full.

Manual tests:

- Buy pack from shop.
- Open pack.
- Pick joker.
- Return to shop without corrupting shop selection or sprites.

## Milestones

1. Add pack data structs.
2. Add pack-open game state.
3. Implement Buffoon Pack generation and option selection.
4. Integrate a pack slot in shop.
5. Add Celestial Pack after hand levels exist.
6. Add Arcana/Standard/Spectral after card modifiers and consumables exist.

