# Joker Event Hooks Spec

## Goal

Complete the joker event plumbing so future jokers can be implemented without repeatedly editing the main scoring loop. This is the highest-priority foundation because many missing Balatro jokers depend on events that are already declared but not dispatched consistently.

## Current State

Relevant files:

- `include/joker.h`
- `source/joker.c`
- `source/joker_effects.c`
- `source/game.c`

`enum JokerEvent` already declares:

- `JOKER_EVENT_ON_JOKER_CREATED`
- `JOKER_EVENT_ON_HAND_PLAYED`
- `JOKER_EVENT_ON_CARD_SCORED`
- `JOKER_EVENT_ON_CARD_SCORED_END`
- `JOKER_EVENT_ON_CARD_HELD`
- `JOKER_EVENT_INDEPENDENT`
- `JOKER_EVENT_ON_HAND_SCORED_END`
- `JOKER_EVENT_ON_HAND_DISCARDED`
- `JOKER_EVENT_ON_ROUND_END`
- `JOKER_EVENT_ON_BLIND_SELECTED`

The scoring loop currently uses several hand/card scoring events. Discard, round-end, and blind-selected events are declared but not visibly dispatched in the current flow.

Known risk: `joker_object_score()` currently calls `joker_get_score_effect(joker_object->joker, card_object->card, ...)`, which assumes `card_object` is non-null. Events that do not involve a specific card need a safe path.

## Requirements

### Functional

- Add a safe helper for scoring all owned jokers for a non-card event.
- Add a safe helper for scoring all owned jokers for a card event.
- Dispatch `JOKER_EVENT_ON_HAND_DISCARDED` after the player commits a discard.
- Dispatch `JOKER_EVENT_ON_BLIND_SELECTED` after the player selects a blind and before the round begins.
- Dispatch `JOKER_EVENT_ON_ROUND_END` before cashout completes or immediately after a blind is beaten, depending on effect semantics.
- Preserve existing scoring order for implemented jokers.
- Ensure Blueprint/Brainstorm can copy compatible events.
- Ensure expiring jokers can expire from any event that permits expiration.
- Ensure money/chips/mult/retrigger/message effects still update display state correctly.

### Non-Functional

- Keep `source/game.c` readable by hiding repeated list iteration in joker/game helpers.
- Prevent null-card crashes for independent/non-card events.
- Avoid dynamic allocation in hot paths.

## Proposed API Changes

In `include/joker.h`:

```c
bool joker_object_score(
    JokerObject* joker_object,
    CardObject* card_object,
    enum JokerEvent joker_event
);
```

Keep the signature, but make `card_object` optional. In `source/joker.c`, pass:

```c
Card* scored_card = card_object ? card_object->card : NULL;
```

Add game-level helpers in `source/game.c` or a new `source/joker_event.c` if the refactor is worth it:

```c
static bool score_next_joker_for_event(ListItr* itr, enum JokerEvent event);
static bool score_next_joker_for_card_event(ListItr* itr, CardObject* card, enum JokerEvent event);
static void score_all_jokers_for_event(enum JokerEvent event);
```

Use iterator-based variants when animations should score one joker per interval. Use all-at-once only for silent/setup events.

## Event Dispatch Points

### Hand Played

Already implemented in the scoring pipeline. Preserve it.

### Hand Discarded

Dispatch after `game_playing_execute_discard()` commits the discard and decrements discards, before selected cards leave the hand.

Reason: discard-trigger jokers should observe the selected hand and current discard count after the discard is consumed.

Milestone behavior:

- Add iterator state similar to `_joker_scored_itr` if discard scoring should animate.
- If no discard jokers exist yet, a simple immediate dispatch is acceptable as a first step.

### Blind Selected

Dispatch when the player presses A on the select button in `game_blind_select_handle_input()`, after `round` increments and before transition to `GAME_STATE_PLAYING`.

Reason: blind-selected jokers may need to alter joker state, create jokers, destroy jokers, or modify money before the first hand is drawn.

### Round End

Dispatch once per completed blind after scoring has resolved and before cashout money is finalized.

Recommended location:

- Add a new round-end substate before `DISPLAY_REWARDS`, or before `DISPLAY_CASHOUT`, so round-end effects have visible animation time.

Do not dispatch round-end on losing a blind unless the joker explicitly needs that later.

## Data Model Notes

No new persistent data is required for the event hook feature itself.

Some future jokers will need:

- Per-joker `scoring_state`.
- Per-joker `persistent_state`.
- More than two state fields eventually. If needed, add a small union or `s32 state[2]`, but do not do that until a concrete joker needs it.

## Tests

Add host-side tests where practical:

- `joker_object_score()` does not crash when `card_object == NULL`.
- An event-only test joker receives `JOKER_EVENT_ON_HAND_DISCARDED`.
- An event-only test joker receives `JOKER_EVENT_ON_BLIND_SELECTED`.
- An event-only test joker receives `JOKER_EVENT_ON_ROUND_END`.
- Existing independent joker effects still work with null scored card.

If full game-state tests are too hard, add targeted pure tests around helper behavior and use compile-time test jokers.

## Milestones

1. Make `joker_object_score()` null-card safe.
2. Add helper functions for owned-joker event dispatch.
3. Wire discard event.
4. Wire blind-selected event.
5. Wire round-end event with an explicit round-end substate.
6. Add focused tests or test hooks.

