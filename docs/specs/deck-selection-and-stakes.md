# Deck Selection and Stakes Spec

## Goal

Add pre-run deck selection and stake difficulty modifiers. Decks and stakes should come after core run systems are deeper, because their main value is changing a complete run.

## Current State

Relevant files:

- `source/game.c`
- `include/game.h`

Current run starts directly from main menu into a default 52-card deck with Red Deck-style 4 hands and 4 discards. There is no deck selection screen, stake selection, unlock state, or run configuration struct.

## Requirements

### Functional

- Add a run configuration selected before game start.
- Support multiple deck definitions.
- Support stake definitions.
- Apply deck/stake modifiers at run initialization.
- Display current deck/stake during selection and/or run.

### Non-Functional

- Keep deck/stake definitions table-driven.
- Do not require save/unlock state for the first implementation.

## Proposed Data Model

```c
typedef enum DeckType
{
    DECK_RED,
    DECK_BLUE,
    DECK_YELLOW,
    DECK_GREEN,
    DECK_BLACK,
    DECK_MAGIC,
    DECK_NEBULA,
    DECK_GHOST,
    DECK_ABANDONED,
    DECK_CHECKERED,
    DECK_ZODIAC,
    DECK_PAINTED,
    DECK_ANAGLYPH,
    DECK_PLASMA,
    DECK_ERRATIC,
    DECK_MAX
} DeckType;

typedef enum StakeType
{
    STAKE_WHITE,
    STAKE_RED,
    STAKE_GREEN,
    STAKE_BLACK,
    STAKE_BLUE,
    STAKE_PURPLE,
    STAKE_ORANGE,
    STAKE_GOLD,
    STAKE_MAX
} StakeType;

typedef struct RunConfig
{
    DeckType deck;
    StakeType stake;
    u32 seed;
} RunConfig;

typedef struct DeckInfo
{
    s8 hands_delta;
    s8 discards_delta;
    s8 hand_size_delta;
    s8 joker_slots_delta;
    s16 starting_money_delta;
    void (*apply_deck)(void);
} DeckInfo;
```

## First Decks

Implement simple decks first:

- Red Deck: baseline.
- Blue Deck: +1 hand.
- Yellow Deck: extra starting money.
- Black Deck: +1 joker slot, -1 hand.

Then:

- Abandoned Deck: remove face cards from starting deck.
- Checkered Deck: only spades/hearts.
- Painted Deck: larger hand size, fewer joker slots.

Delay decks that depend on missing systems:

- Magic Deck: tarot/consumables.
- Nebula Deck: planet/telescope behavior.
- Ghost Deck: spectral/cards.
- Zodiac Deck: vouchers/packs.
- Anaglyph Deck: tags.
- Plasma Deck: score balancing rules.
- Erratic Deck: randomized ranks/suits.

## Stake Effects

Start with simple score/economy modifiers:

- White Stake: baseline.
- Red Stake: small blind scaling or reward modifier.
- Green/Black/Blue/Purple/Orange/Gold later as full Balatro systems mature.

Stake implementation should modify:

- Blind requirements.
- Rewards/economy.
- Shop prices.
- Discards/hands.
- Future perishable/rental/eternal stickers once joker stickers exist.

## UI Flow

Main menu should gain:

- Play.
- Deck/stake selection screen before run start.

Minimum selection screen:

- Deck list.
- Stake selector.
- Start run.
- Back.

## Integration Points

`game_start()` should accept or read `RunConfig`.

Run initialization should:

- Clear previous run.
- Apply base values.
- Apply deck modifiers.
- Apply stake modifiers.
- Create starting deck based on deck type.
- Initialize money, hand size, hands, discards, joker slots.

## Tests

Pure tests:

- Red deck matches current baseline.
- Blue deck adds one hand.
- Yellow deck increases starting money.
- Black deck changes joker slots and hands.
- Abandoned/Checkered deck builders produce expected card counts.

Manual tests:

- Select deck and start run.
- Verify displayed hands/discards/money/deck size.
- Restart clears previous deck state.

## Milestones

1. Add `RunConfig`, deck enum, and deck registry.
2. Route `game_start()` through run config.
3. Add minimal deck selection screen.
4. Implement Red/Blue/Yellow/Black decks.
5. Add deck builders for Abandoned/Checkered/Painted.
6. Add stake enum and White/Red stake.
7. Expand stake effects after meta systems exist.

