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

The shop now uses typed `ShopItem` wrappers. It shows two joker offer slots plus one separate visible Buffoon, Celestial, Arcana, or Standard Pack area. `GAME_STATE_PACK_OPEN` uses a dedicated pack-opening background with a skip button, then returns to the same shop visit without consuming the blind after the pack resolves.

Implemented pack families:

- Buffoon Packs generate distinct joker options, allow the configured number of picks, return unpicked jokers to availability, and preserve the existing Buffoon behavior.
- Celestial Packs generate distinct Planet card sprite options. Picking a Planet immediately upgrades its matching hand level; it does not create or store a consumable card.
- Arcana Packs generate distinct enabled Tarot options as Tarot card sprites. Picking an enhancement Tarot enters a card-targeting substate over temporary card views backed by run `Card` pointers, enforces target count, applies the enhancement immediately, and returns to the same shop visit.
- Standard Packs generate playing-card options with base-game modifier rates, render them with existing card sprites through temporary `CardObject` views, and add chosen cards to the discard pile so they enter future deck shuffles.

Still pending:

- Spectral pack option generation.
- Pack-specific art, descriptions, and full tooltip UI.
- Consumable inventory.
- Voucher-adjusted modifier rates for Standard Pack cards.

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
- Arcana Pack: generate distinct enabled Tarot options, choose the configured number, target temporary card views backed by run `Card` pointers when required, and immediately apply card enhancements.
- Standard Pack: generate playing-card options, choose the configured number, and add chosen cards to the discard pile for future shuffles.

Later:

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

## Arcana Pack First Implementation

Status: complete for the smallest playable immediate-use Tarot slice.

When opened:

- Generate `options_count` distinct enabled Tarots using `pack_pick_distinct_tarots()`.
- Render randomized recipient playing cards and Tarot card sprites at the same time.
- If selected:
  - Build temporary `CardObject` views from cards in the deck, discard pile, or hand, then mutate the underlying `Card`.
  - Select recipient playing cards first, then choose the Tarot card that applies to them.
  - Enforce the chosen Tarot's min/max target count before applying.
  - Apply Empress, Hierophant, Lovers, Chariot, and Devil as enhancement setters.
  - Remove the used Tarot option and exit once `picks_allowed` choices have been used.
- If targeting is canceled:
  - Clear target selection and return to the Tarot choice list.
- If skipped:
  - Exit without changing cards.
  - Return to the same shop visit.

Justice is defined in Tarot data but disabled until Glass Card scoring/break behavior is modeled cleanly.

This slice intentionally does not add consumable slots, held Tarot cards, delayed use, Spectral cards, or a full Tarot roster.

## Standard Pack First Implementation

Status: complete for the smallest playable playing-card acquisition slice.

When opened:

- Generate `options_count` playing-card options using random suit/rank pairs plus base-game modifier rates: 40% chance for one of the 8 enhancements, 20% chance for one of the 4 seals, and edition chances of 4% Foil, 2.8% Holographic, and 1.2% Polychrome.
- Render options with existing card sprites through temporary `CardObject` views; no final Standard Pack-specific option art is required.
- Allow the configured number of picks.
- If selected:
  - Transfer the selected generated `Card*` into the run discard pile so it persists and can enter the deck on a later shuffle.
  - Detach the temporary `CardObject` from that `Card*` before pack cleanup so the transferred card is not destroyed with the temporary view.
  - Remove the selected option and exit once `picks_allowed` choices have been used.
- If skipped:
  - Destroy all unchosen generated `Card*` options and their temporary views.
  - Return to the same shop visit.

The first pass intentionally allows duplicate suit/rank cards and does not include consumable inventory, a deck browser, card removal, voucher-adjusted modifier rates, Spectral Packs, Vouchers, Deck Selection, or Save/Meta UI. Discard-pile insertion is used because the selected card becomes run-owned immediately without appearing in the current hand, and the existing draw/shuffle path can later fold discard contents back into the deck.

## Shop Integration

Status: partially complete. The shop uses `_shop_items_list` and typed `ShopItem` wrappers for `SHOP_ITEM_JOKER` and `SHOP_ITEM_PACK`. Buffoon, Celestial, Arcana, and Standard Packs currently render in a separate lower shop area with pack preview sprites plus a small text label until full tooltips exist.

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
- Arcana pack generates distinct enabled Tarot choices.
- Standard pack generates playing-card options with base-game modifier rates.
- Tarot target count validation accepts only each Tarot's authored min/max range.
- Picking a Celestial Planet immediately upgrades only the matching hand.
- Picking a Standard Pack card transfers that card to the discard pile.
- Picked joker moves to owned list.
- Unpicked jokers return to availability.
- Unchosen Standard Pack generated cards are destroyed rather than leaked or added to the run.
- Pack cannot add joker if owned joker slots are full.

Manual tests:

- Buy pack from shop.
- Open pack.
- Pick joker.
- Pick Planet and verify the hand level/chips/mult update.
- Pick Tarot, select valid target cards, and verify the card enhancement persists through hand/discard/draw movement.
- Pick a Standard Pack card, return to shop, and verify the card can appear after a later draw/shuffle path.
- Skip a Standard Pack and verify no generated card is added.
- Cancel Tarot targeting and verify the pack returns to the Tarot choice list.
- Use the visible skip button and verify the pack closes without taking an option.
- Return to shop without corrupting shop selection or sprites.

## Milestones

1. Add pack data structs. Complete.
2. Add pack-open game state. Complete.
3. Implement Buffoon Pack generation and option selection. Complete.
4. Integrate a pack item into the typed shop. Complete for a visible separate pack area.
5. Add Celestial Pack. Complete for Planet card sprite options with immediate Planet upgrades.
6. Add Arcana Pack. Complete for immediate-use enhancement Tarots with Tarot option sprites.
7. Add Standard Pack. Complete for playing-card options that transfer chosen cards to the discard pile.
8. Add Spectral after card targeting and card-modifier systems mature.
