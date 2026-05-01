# Save, Meta, and Utility UI Spec

## Goal

Add supporting UI and persistence systems: pause, deck peek, seed display/input, settings, collection/stats, unlocks, and save/load. These are important for polish but should generally follow core gameplay depth.

## Current State

Relevant files:

- `include/game.h`
- `source/game.c`
- `source/main.c`

Declared but not implemented:

- `PAUSE_GAME`

Partially implemented:

- `PEEK_DECK` opens a first-pass Deck View with `START` during active-round `HAND_SELECT`.
  It shows compact text entries and counts for draw deck, hand, played, discard, and total,
  then returns to the live round without consuming an action.

There is no save system, settings menu, seed UI, collection UI, profile state, or run summary.

## Requirements

### Functional

- Add pause menu during run.
- Add deck peek/view screen.
- Show current seed and eventually allow seed input.
- Store persistent settings.
- Store unlocks/collection/stats later.
- Add run summary after win/loss.

### Non-Functional

- Keep save data versioned.
- Make persistence optional/no-op on platforms or flashcarts where save handling is unavailable.
- Avoid saving every frame.

## Proposed Game States

Add states as needed:

```c
GAME_STATE_PAUSE_MENU
GAME_STATE_DECK_VIEW
GAME_STATE_RUN_SUMMARY
GAME_STATE_SETTINGS
GAME_STATE_COLLECTION
GAME_STATE_DECK_SELECT
```

For modal behavior, store previous state:

```c
static enum GameState paused_from_state;
```

## Pause Menu

Open with `PAUSE_GAME` when in compatible states.

Options:

- Resume.
- Deck.
- Settings.
- Main Menu / New Run, later.

First implementation can include Resume only plus Deck View.

## Deck Peek

Open with `PEEK_DECK` or from pause. The current first-pass binding is `START`
during active-round hand selection.

Minimum:

- Display remaining deck count.
- Display discard count.
- Show cards in deck/discard if identity is allowed.

Later:

- Sort/filter by suit/rank.
- Hide unknown cards when blind effects require hidden information.

## Seed UI

Current seed is generated from main menu timer/input changes.

Add:

- Display seed on run start or pause.
- Optional seed input screen before run.
- Store seed in `RunConfig`.

## Save Data Model

```c
#define SAVE_MAGIC 0x4742414C // "GBAL"
#define SAVE_VERSION 1

typedef struct SaveData
{
    u32 magic;
    u16 version;
    u16 checksum;
    u8 settings;
    u8 unlocked_decks[DECK_MAX];
    u8 unlocked_stakes[DECK_MAX];
    u32 runs_started;
    u32 runs_won;
    u32 best_score;
} SaveData;
```

Settings can be bit-packed initially:

- Text speed/game speed.
- Audio enabled.
- Screen shake enabled.

## Persistence Strategy

GBA save support needs a deliberate hardware choice:

- SRAM is simplest conceptually.
- Flash/EEPROM may be required depending on build target.

First milestone can define the save struct and use an in-memory save until hardware save support is confirmed.

## Run Summary

After win/loss:

- Ante reached.
- Round reached.
- Final money.
- Best hand score if tracked.
- Seed.
- Deck/stake.

Do this after `RunConfig` exists.

## Tests

Pure tests:

- Save checksum validation.
- Save version mismatch handling.
- Default save initialization.
- RunConfig seed round-trip.

Manual tests:

- Pause and resume during round.
- Open deck view and return.
- Start seeded run and verify repeatability.
- Save settings and reload if hardware save support exists.

## Milestones

1. Add pause state and resume behavior.
2. Add deck view state.
3. Add seed display in pause/run summary.
4. Add run summary.
5. Add settings data model.
6. Add save data struct/checksum/defaults.
7. Wire hardware persistence.
8. Add collection/unlock/stat screens.
