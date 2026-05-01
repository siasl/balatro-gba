# Playing Card Modifiers Spec

## Goal

Expand playing cards beyond suit/rank by adding enhancements, editions, and seals. This enables tarot cards, spectral cards, Standard Packs, many jokers, and much richer scoring.

## Current State

Relevant files:

- `include/card.h`
- `source/card.c`
- `source/game.c`
- `source/hand_analysis.c`
- `source/joker_effects.c`

`Card` now stores persistent modifier fields:

```c
typedef struct Card
{
    u8 suit;
    u8 rank;
    u8 enhancement;
    u8 edition;
    u8 seal;
} Card;
```

First-pass Standard Packs generate random suit/rank cards with base-game modifier odds: 40% enhancement, 20% seal, and edition rates of 4% Foil, 2.8% Holographic, and 1.2% Polychrome. Duplicate suit/rank cards are allowed, and chosen generated cards transfer into the discard pile so they persist into future deck shuffles.

## Requirements

### Functional

- Add persistent card modifier fields.
- Apply modifier effects during scoring and held-card phases.
- Render or otherwise communicate modified card state.
- Support future tarot/spectral effects that mutate cards.
- Keep unmodified cards compact and simple.

### Non-Functional

- Avoid large per-card heap allocations.
- Keep card copy/destroy behavior straightforward.
- Make modifier scoring order explicit.

## Current Data Model

In `include/card.h`:

```c
typedef enum CardEnhancement
{
    CARD_ENHANCEMENT_NONE,
    CARD_ENHANCEMENT_BONUS,
    CARD_ENHANCEMENT_MULT,
    CARD_ENHANCEMENT_WILD,
    CARD_ENHANCEMENT_GLASS,
    CARD_ENHANCEMENT_STEEL,
    CARD_ENHANCEMENT_STONE,
    CARD_ENHANCEMENT_GOLD,
    CARD_ENHANCEMENT_LUCKY,
} CardEnhancement;

typedef enum CardEdition
{
    CARD_EDITION_NONE,
    CARD_EDITION_FOIL,
    CARD_EDITION_HOLOGRAPHIC,
    CARD_EDITION_POLYCHROME,
} CardEdition;

typedef enum CardSeal
{
    CARD_SEAL_NONE,
    CARD_SEAL_GOLD,
    CARD_SEAL_RED,
    CARD_SEAL_BLUE,
    CARD_SEAL_PURPLE,
} CardSeal;

typedef struct Card
{
    u8 suit;
    u8 rank;
    u8 enhancement;
    u8 edition;
    u8 seal;
} Card;
```

Use `u8` fields to keep struct compact.

## Scoring Order

Recommended order:

1. Determine hand type using suit/rank/enhancement rules.
2. Select scoring cards.
3. Score card base chips unless debuffed or Stone-specific.
4. Apply card enhancement effect.
5. Apply card edition effect.
6. Dispatch card-scored jokers.
7. Dispatch card-scored-end retriggers.
8. Score held-card effects, including Steel/Gold/Blue Seal style effects.

## Initial Modifier Set

Start with:

- Bonus Card: +chips when scored. Implemented.
- Mult Card: +mult when scored. Implemented.
- Wild Card: counts as any suit for flush/debuff purposes. Implemented.
- Glass Card: X2 Mult when scored, 1 in 4 chance to break after scoring. Implemented.
- Steel Card: XMult while held. Implemented.
- Gold Card: money at round end while held. Implemented.

Later:

- Lucky Card.
- Stone Card.
- Seals.
- Card editions.

## Hand Analysis Changes

Wild Card:

- `get_hand_distribution()` and played-card analysis need a way to treat wild cards as flexible suits.
- For first implementation, a wild card can count toward all suits during flush detection.
- Be careful not to overcount multiple wilds incorrectly. A helper like `hand_contains_flush_with_wilds()` may be cleaner than changing suit distribution semantics globally.

Stone Card:

- Stone should not have rank/suit for hand formation.
- Implement after simpler modifiers.

## Rendering

Implemented:

- `card_object_set_sprite()` still copies the base `deck_gfx` card into a per-card OBJ tile slot.
- After that copy, `source/card.c` mutates the copied 4bpp tile pixels for first-pass enhancement visuals. This does not allocate extra OBJ sprites or affine matrices.
- Bonus and Mult recolor the card border toward blue and red.
- Wild recolors suit pixels outside the corner rank areas to white, keeping corner ranks readable while making the card read suitless.
- Glass, Steel, and Gold recolor the card-face highlight pixels with dedicated card-palette entries in otherwise unused palette slots.
- Blind-debuff X rendering runs after enhancement recoloring so debuffs remain visually dominant.

Long-term:

- Revisit whether some modifiers should use icon/overlay composition into the same copied tile slot. Avoid separate overlay OBJ sprites unless sprite-object, affine, layer, and cleanup pressure has been explicitly re-evaluated.
- Add rendering for editions, seals, Stone, and Lucky when those mechanics are implemented.

## API Additions

```c
void card_set_enhancement(Card* card, CardEnhancement enhancement);
void card_set_edition(Card* card, CardEdition edition);
void card_set_seal(Card* card, CardSeal seal);
bool card_is_wild(const Card* card);
bool card_has_suit_for_scoring(const Card* card, u8 suit);
```

## Tests

Pure tests:

- New cards default to no modifiers.
- Bonus/Mult/Glass modify score only when card scores.
- Steel modifies score only when held.
- Gold pays at round end only when held.
- Wild contributes to flush detection.

Manual tests:

- Modified card displays a marker.
- Modified cards survive draw/discard/shuffle. Arcana Pack enhancement acquisition should be emulator-verified against this path.
- Standard Pack-added cards, including generated modifiers, survive discard-pile ownership and can enter later deck shuffles.
- Modified cards reset only on new run, not between rounds.

## Milestones

1. Extend `Card` struct and initialization. Complete.
2. Add helper APIs. Complete.
3. Add Bonus and Mult scoring. Complete.
4. Add Steel and Gold held/round-end behavior. Complete.
5. Add Wild flush behavior. Complete.
6. Add Glass break behavior. Complete.
7. Add Stone and Lucky behavior.
8. Add editions and seals.
