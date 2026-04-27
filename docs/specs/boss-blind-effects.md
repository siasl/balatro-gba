# Boss Blind Effects Spec

## Goal

Implement gameplay effects for boss and showdown blinds. Blind tokens, colors, rewards, and requirements already exist, but current blinds do not meaningfully alter play beyond score requirements/rewards.

## Current State

Relevant files:

- `include/blind.h`
- `source/blind.c`
- `source/game.c`
- `source/card.c`
- `source/hand_analysis.c`

`enum BlindType` already defines normal, boss, and showdown blinds. `blind_get_requirement()` and `blind_get_reward()` are implemented. Comments note that some blinds, such as Wall and Vessel, need special score requirement effects later.

## Requirements

### Functional

- Add a blind-effect layer that can affect:
  - Required score.
  - Available hands/discards.
  - Whether specific suits/ranks/cards are debuffed.
  - Whether specific hand types are allowed.
  - Whether cards are face-down/flipped.
  - Money loss or other scoring side effects.
- Apply effects only for the current blind.
- Reset all blind effect state when leaving the blind.
- Display enough information for the player to understand the active blind.

### Non-Functional

- Keep per-card checks cheap during scoring.
- Prefer data tables plus small switch handlers.
- Do not bake blind behavior into hand-analysis code unless the behavior truly changes hand recognition.

## Proposed Data Model

In `include/blind.h`:

```c
typedef enum BlindEffectKind
{
    BLIND_EFFECT_NONE,
    BLIND_EFFECT_SCORE_MULT,
    BLIND_EFFECT_DISABLE_DISCARDS,
    BLIND_EFFECT_ONE_HAND,
    BLIND_EFFECT_DEBUFF_SUIT,
    BLIND_EFFECT_DEBUFF_FACE_CARDS,
    BLIND_EFFECT_REQUIRE_UNIQUE_HANDS,
    BLIND_EFFECT_REQUIRE_SINGLE_HAND_TYPE,
    BLIND_EFFECT_FLIP_CARDS,
    BLIND_EFFECT_MONEY_PER_CARD,
} BlindEffectKind;

typedef struct BlindEffect
{
    BlindEffectKind kind;
    s32 param0;
    s32 param1;
} BlindEffect;

typedef struct
{
    enum BlindType type;
    FIXED score_req_multipler;
    s32 reward;
    BlindEffect effect;
} Blind;
```

Use `param0` for suit/rank/multiplier/count depending on kind.

Add helpers:

```c
const BlindEffect* blind_get_effect(enum BlindType type);
bool blind_card_is_debuffed(enum BlindType type, const Card* card);
bool blind_hand_type_is_allowed(enum BlindType type, enum HandType hand_type);
int blind_get_hand_limit(enum BlindType type, int base_hands);
int blind_get_discard_limit(enum BlindType type, int base_discards);
```

## Implementation Strategy

### Phase 1: Easy Score/Count Effects

Implement first:

- The Wall: larger score requirement.
- The Vessel: larger score requirement.
- The Water: zero discards.
- The Needle: one hand.

These effects do not require per-card debuff display.

### Phase 2: Suit Debuffs

Implement:

- The Club: clubs debuffed.
- The Goad: spades debuffed.
- The Head: hearts debuffed.
- The Window: diamonds debuffed.

Scoring behavior:

- Debuffed scoring cards should not add their chip value.
- Joker effects that care about scored cards need a policy:
  - Preferred: a debuffed card still participates in hand formation but does not score card chips or card-scored joker triggers unless full Balatro behavior says otherwise.
  - Document exact chosen behavior in code comments.

UI behavior:

- Add a visual treatment for debuffed cards if feasible, such as palette dimming or a small overlay.

### Phase 3: Hand Restrictions

Implement:

- The Eye: no repeated hand type this round.
- The Mouth: only one hand type this round.
- The Psychic: must play 5 cards.

Game state needed:

```c
static u16 hand_types_played_this_round;
static enum HandType first_hand_type_this_round;
```

Validate in `can_play_hand()` or just before `game_playing_execute_play_hand()`.

### Phase 4: Face/Card Visibility Effects

Implement later:

- The House.
- The Fish.
- The Mark.
- The Wheel.

These require card face-down rendering, hidden card identity UI rules, or random card state.

## Round Lifecycle

On blind selected:

- Apply blind hand/discard limits before drawing.
- Clear per-blind tracking state.
- Dispatch `JOKER_EVENT_ON_BLIND_SELECTED` after blind effects initialize.

On round end:

- Clear debuff/restriction tracking.
- Restore base hands/discards after cashout.

## Tests

Pure tests:

- `blind_get_requirement()` returns special requirements for Wall/Vessel.
- Suit debuff helper returns true for matching suits only.
- Hand/discard limit helpers return correct values.
- Hand-type restriction tracking rejects invalid repeated/different hands.

Manual/emulator tests:

- Water starts with no discards.
- Needle starts with one hand.
- Debuffed suit cards visibly indicate debuff and do not score card chips.
- Eye/Mouth/Psychic prevent invalid play or clearly communicate failure.

## Milestones

1. Add `BlindEffect` data and helper API.
2. Implement Wall/Vessel/Water/Needle.
3. Implement suit debuffs.
4. Implement hand restrictions.
5. Implement face-down/card-visibility blinds.
6. Add showdown-specific behavior.

