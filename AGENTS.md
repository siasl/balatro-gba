# AGENTS.md

This file is a quick architectural map for agentic coding runs. It is meant to help future agents get productive without reading the entire project first.

## Project Summary

Balatro-GBA is a Game Boy Advance demake of Balatro written in C using devkitARM/libtonc and Maxmod. The current game is a playable minimal Balatro-style run loop: splash screen, main menu, blind selection, round play, scoring, round-end cashout, a typed-item shop with jokers plus Buffoon/Celestial/Arcana/Standard Packs, win/lose, and restart.

It is not a full Balatro implementation yet. See `FEATURE_STATUS.md` for the current implemented/not-implemented matrix and `docs/specs/` for implementation specs for planned systems.

Unless the user says otherwise, assume work is targeting the current GBA game in `source/` and `include/`, not generated files in `build/`.

## How Agents Should Use This File

At the start of a coding run:

1. Read this file.
2. Read `LEARNINGS.md`.
3. Read `FEATURE_STATUS.md` if the task touches gameplay scope or asks what exists.
4. Read the relevant spec in `docs/specs/` if the task is roadmap work.
5. Inspect the existing module before editing; most systems have project-specific ownership and timing assumptions.

This file should stay practical. If you discover a costly invariant, workflow trap, or architecture fact that future agents need, add it here or to a linked doc.

## Source-of-Truth Docs

- `AGENTS.md`: this architecture and workflow guide for agents.
- `CODEX.md`: Codex-specific workflow, review, and subagent guidance.
- `LEARNINGS.md`: durable engineering lessons and project-wide wisdom.
- `FEATURE_STATUS.md`: current implemented vs. not-implemented feature inventory.
- `docs/specs/README.md`: roadmap index and recommended implementation order.
- `docs/specs/*.md`: implementation specs for planned gameplay systems.
- `README.md`: user-facing project/build overview.
- `tests/README`: host-test context.

## Cross-Cutting Invariants

- The game is frame-driven. Work that changes gameplay timing must account for `timer`, substates, and `FRAMES(x)`.
- `source/game.c` is currently the owner of most run state. Do not assume `GameVariables` is populated; it is an empty WIP refactor target.
- The state machine is authoritative. New flows should be represented as states/substates rather than hidden blocking loops.
- Sprites have ownership. Destroying `CardObject` or `JokerObject` normally destroys its sprite object too.
- Card array order and visual order differ. Hand selection index is converted through `hand_sel_idx_to_card_idx()`.
- Sorting/reordering cards destroys and recreates sprites to preserve object layers.
- Shop logic now routes through a `ShopItem` wrapper in `source/game.c`. Jokers plus Buffoon, Celestial, Arcana, and first-pass Standard Pack items are generated today; other shop families remain pending.
- Boss blinds exist as data/graphics with an effect metadata layer. Wall/Vessel requirements, Water/Needle limits, suit-debuff scoring, and Eye/Mouth/Psychic hand-restriction validation are wired, but most boss effects are still pending.
- Pause Menu is a top-level `GAME_STATE_PAUSE` state, reachable with `START` during active-round `HAND_SELECT`, blind selection, and the shop. It saves/restores the previous state's screenblock, timer, substate, and `REG_DISPCNT` (hiding the affine background and all sprites) so returning does not re-run `on_init()` or shuffle the deck. Resume returns cleanly; Deck View opens the existing Deck View flow; Restart Run resets the run via `game_start()`.
- Deck View is a modal state reachable from the Pause Menu or from the deck-row `A` button during `HAND_SELECT`. It enters/leaves through explicit helpers instead of normal `GAME_STATE_PLAYING` transitions so `game_round_on_init()` is not re-run. It renders compact text from draw/hand/played/discard via `deck_view_collect_entries()` and does not allocate or destroy card sprites.
- Tags: each ante pre-rolls a Tag for the Small and Big Blind in `_blind_tags[]` and previews them as 8x8 sprites next to the blinds on the blind-select screen. Sprites use `TAG_PB_SMALL` (15) and `TAG_PB_BIG` (14), reserved by lowering `JOKER_LAST_PB`. Tile data and palettes live in `graphics/tags.png`, pre-processed by `scripts/quantize_tags.py` into 16 sub-palettes packed in `tagsPal[256]`; runtime copies the sub-palette for tag `gfx_index % 16`. Skipping a blind applies its previewed Tag: Investment/Handy/Garbage pay on skip, Coupon queues in `_pending_tags` and drains inside `game_shop_create_items()`. Re-roll happens once per ante alongside the boss-blind reroll. Buffoon Tag and the rest of the roster are deferred.
- The card model includes suit/rank plus enhancement, edition, and seal fields. Bonus, Mult, Steel, Gold, Glass, and Wild helpers are wired, and Arcana Packs can acquire those enhancements immediately. First-pass enhancement visuals are rendered by recoloring each card's copied OBJ tile slot in `source/card.c`; editions/seals and Stone/Lucky behavior remain pending. Scored modifiers that mutate persistent card state (e.g., Glass breaking) must refresh the card sprite via `card_object_refresh_visual()` if the card is still on screen.
- GBA constraints matter: prefer small static tables, predictable memory, and cheap per-frame logic.

## Engineering Style

- Keep changes scoped to the feature being implemented.
- Prefer table-driven content for jokers, blinds, planets, vouchers, decks, packs, and hand values.
- Prefer explicit state transitions over implicit side effects.
- Name side-effecting helpers clearly. A helper that mutates global run state, sprite state, money, or lists should say so in its name or be very local.
- Document invariants, not obvious mechanics. Good comments explain ordering, ownership, timing, memory constraints, or why a weird GBA-specific step exists.
- Avoid broad refactors mixed with content additions unless the spec calls for the refactor.
- Add pure helper tests when logic can run on host. Gameplay/UI behavior may still need emulator/manual verification.

## Close-the-Loop Expectations

For code changes, do not stop at editing:

1. Build if the toolchain is available.
2. Run relevant host tests if the change touches utilities or pure logic.
3. If the toolchain is unavailable, say that clearly and explain what was not verified.
4. For UI/gameplay changes, describe the emulator/manual path that should be checked if automated verification is not available.

For documentation-only changes, a readback/sanity check is enough; no build is required.

## Build Shape

- Main target is built by `Makefile`.
- Source directories: `source`, `source/game`.
- Include directories: `include`, `include/game`.
- Generated build output goes to `build/`.
- Graphics are processed from `graphics/*.png` plus matching `.grit` files.
- Font source is `font/gbalatro_sys8.png`, converted by `scripts/generate_font.py`.
- Audio source files live in `audio/` and are packed through Maxmod into `soundbank.bin`.

The build requires `DEVKITPRO` and `DEVKITARM`. `make` produces the ROM in `build/balatro-gba.gba`.

## Build and Test Commands

Run commands from the repo root unless noted.

Build ROM:

```sh
make
```

Clean build artifacts:

```sh
make clean
```

Run host tests:

```sh
tests/run_tests.sh
```

Build ROM with emulator debug logging for slow frames:

```sh
make PERF_LOG=1
```

This uses tonc's no$gba debug output path and logs post-VBlank work frames that cross the configured cycle threshold.

Run an individual host-test directory:

```sh
make -C tests/blind
make -C tests/hand_levels
make -C tests/card
make -C tests/list
make -C tests/bitset
make -C tests/util
make -C tests/pool
```

Build/test prerequisites:

- ROM builds require `DEVKITPRO` and `DEVKITARM`.
- Host tests require a C compiler compatible with the project's C standard expectations.
- The Makefile uses `-Werror`; warnings are build failures.
- Generated `build/` files should usually not be edited by hand.

## Runtime Entry Point

The program starts in `source/main.c`.

Important functions:

- `init()`: initializes interrupts, TTE text, video mode, windows/blending, Maxmod, affine background, sprites, cards, blinds, jokers, game state, then enters splash state.
- `update()`: updates affine background, then game logic.
- `draw()`: draws sprites.
- `main()`: waits for VBlank, advances Maxmod, polls keys, updates, draws.

Core frame order:

1. `VBlankIntrWait()`
2. `mmFrame()`
3. `key_poll()`
4. `update()`
5. `draw()`

## Game State Architecture

The state machine is defined by `enum GameState` in `include/game.h`, using the X-macro table in `include/def_state_info_table.h`.

Current state table:

- `GAME_STATE_SPLASH_SCREEN`
- `GAME_STATE_MAIN_MENU`
- `GAME_STATE_PLAYING`
- `GAME_STATE_ROUND_END`
- `GAME_STATE_SHOP`
- `GAME_STATE_BLIND_SELECT`
- `GAME_STATE_PACK_OPEN`
- `GAME_STATE_LOSE`
- `GAME_STATE_WIN`

Each state has `on_init`, `on_update`, and `on_exit` callbacks. `source/game.c` owns the state table and most gameplay globals.

Important functions:

- `game_init()`: initializes run-level state, lists, blinds, money, score, ante, hands/discards, joker availability, blind tokens.
- `game_update()`: advances timer, updates jokers, then calls current state update.
- `game_change_state(new_state)`: exits old state, resets timer/substate, initializes new state.

Several states also have substates stored in `state_info[game_state].substate`, especially shop, blind select, and round end.

## Current Gameplay Loop

The normal run flow is:

1. Splash screen.
2. Main menu.
3. `game_start()` initializes a standard 52-card deck and enters blind select.
4. Blind select chooses or skips Small/Big/Boss blind.
5. Playing state draws cards, handles selection, discard, play, scoring, and round-over checks.
6. Round end shows reward/cashout UI and resets hands/discards/score.
7. Shop offers two jokers, reroll, sell owned jokers, or next round.
8. Shop exit increments blind state and returns to blind select.
9. Beating boss blinds advances ante.
10. Beating Ante 8 wins; running out of hands below score loses.

## Major Game Globals

Most game state currently lives as file-static variables in `source/game.c`.

Important groups:

- Run state: `round`, `ante`, `money`, `score`, `temp_score`.
- Blind state: `current_blind`, `next_boss_blind`, `blinds_states`, `boss_rolled_this_ante`.
- Hand state: `hand_state`, `play_state`, `hand_type`, `_contained_hands`.
- Resources: `hands`, `discards`, `max_hands`, `max_discards`, `hand_size`.
- Scoring: `chips`, `mult`, `retrigger`, `scored_card_index`.
- Card stacks:
  - `deck[MAX_DECK_SIZE]`
  - `hand[MAX_HAND_SIZE]`
  - `played[MAX_SELECTION_SIZE]`
  - `discard_pile[MAX_DECK_SIZE]`
- Joker and shop lists:
  - `_owned_jokers_list`
  - `_discarded_jokers_list`
  - `_expired_jokers_list`
  - `_shop_items_list`
- Shop joker availability: `_avail_jokers_bitset`.

`include/game_variables.h` defines an empty `GameVariables` struct marked WIP. Do not assume current gameplay state is inside it.

## Card and Hand System

Files:

- `include/card.h`
- `source/card.c`
- `include/hand_analysis.h`
- `source/hand_analysis.c`
- `include/hand_levels.h`
- `source/hand_levels.c`

`Card` currently stores:

- `suit`
- `rank`
- `enhancement`
- `edition`
- `seal`

`CardObject` wraps a `Card*`, `SpriteObject*`, and selected flag.

Card modifier storage, Wild suit helpers, and first-pass enhancement recolor visuals exist, but editions, seals, Stone, Lucky, and several full modifier behaviors are still not implemented. Specs for completing those systems are in `docs/specs/playing-card-modifiers.md`.

Hand values are level-aware through `hand_levels`. New runs reset each hand to level 1, and Royal Flush follows the Straight Flush upgrade path while retaining its display name.

Hand detection:

- `get_hand_distribution()`: counts selected cards in hand.
- `get_played_distribution()`: counts played cards.
- `hand_contains_*()` helpers detect hand patterns.
- `compute_contained_hand_types()` in `source/game.c` derives all contained hand types.
- `compute_hand_type()` selects the strongest hand.

Implemented hand types are in `enum HandType` in `include/game.h`, from `HIGH_CARD` through `FLUSH_FIVE`.

Special current joker hooks:

- `is_shortcut_joker_active()` changes straight detection.
- `get_straight_and_flush_size()` changes straight/flush length, currently for Four Fingers.
- `card_is_face()` treats all cards as face cards if Pareidolia is owned.

## Scoring Architecture

Scoring is driven mostly by `hand_state` and `play_state` in `source/game.c`.

Hand states:

- `HAND_DRAW`
- `HAND_SELECT`
- `HAND_SHUFFLING`
- `HAND_DISCARD`
- `HAND_PLAY`
- `HAND_PLAYING`

Play states:

- `PLAY_STARTING`
- `PLAY_BEFORE_SCORING`
- `PLAY_SCORING_CARDS`
- `PLAY_SCORING_CARD_JOKERS`
- `PLAY_SCORING_HELD_CARDS`
- `PLAY_SCORING_INDEPENDENT_JOKERS`
- `PLAY_SCORING_HAND_SCORED_END`
- `PLAY_ENDING`
- `PLAY_ENDED`

Scoring flow:

1. `set_hand()` computes selected hand type and level-aware chips/mult.
2. Playing selected cards moves them from `hand` into `played`.
3. `select_cards_in_played_hand()` marks which played cards score.
4. `PLAY_BEFORE_SCORING` triggers `JOKER_EVENT_ON_HAND_PLAYED`.
5. `PLAY_SCORING_CARDS` scores each scoring card's base chip value.
6. `PLAY_SCORING_CARD_JOKERS` triggers card-scored and card-scored-end jokers.
7. `PLAY_SCORING_HELD_CARDS` triggers held-card jokers.
8. `PLAY_SCORING_INDEPENDENT_JOKERS` triggers independent jokers.
9. `PLAY_SCORING_HAND_SCORED_END` triggers hand-end jokers.
10. `PLAY_ENDING` converts chips * mult into temporary score.
11. `PLAY_ENDED` lerps temporary score into round score.

Non-card joker events are null-card safe. The game dispatches hand-discarded, blind-selected, and round-end events immediately; there is not yet a dedicated animation substate for those event types.

## Joker Architecture

Files:

- `include/joker.h`
- `source/joker.c`
- `source/joker_effects.c`

`Joker` stores:

- `id`
- `modifier`
- `value`
- `rarity`
- `scoring_state`
- `persistent_state`

`JokerObject` wraps a `Joker*` plus `SpriteObject*`.

Joker registry:

- Defined in `source/joker_effects.c` as `joker_registry[]`.
- Registry index is the joker ID.
- `get_joker_registry_entry(id)` returns rarity, base value, and effect function.
- Current registry contains IDs 0 through 52.

Joker effects:

- Effect functions return bit flags such as chips, mult, XMult, money, retrigger, expire, message.
- Shared output uses `static JokerEffect shared_joker_effect`.
- Effects are event-gated with macros like `SCORE_ON_EVENT_ONLY`.

Joker graphics:

- `source/joker.c` maps joker IDs to spritesheets and palettes.
- Joker sprite palette banks are allocated/reused dynamically.

Special ownership behavior:

- Adding/removing Four Fingers increments/decrements `four_fingers_joker_count`.
- Adding/removing Shortcut increments/decrements `shortcut_joker_count`.
- Pareidolia is checked by `card_is_face()`.

Shop availability:

- `_avail_jokers_bitset` tracks which joker IDs are available for shop generation.
- Bought jokers are removed from availability.
- Sold or unbought returned jokers are made available again.

## Blind Architecture

Files:

- `include/blind.h`
- `source/blind.c`

Blind types include:

- Small and Big.
- Boss blinds: Hook through Mark.
- Showdown blinds: Acorn, Leaf, Vessel, Heart, Bell.

`Blind` currently stores:

- `type`
- `score_req_multipler`
- `reward`
- `effect`

Implemented:

- Requirement lookup by ante.
- Reward lookup.
- Effect metadata lookup.
- Wall and Vessel score requirement effects.
- Water and Needle round resource limits.
- Boss/showdown rolling from unbeaten lists.
- Marking beaten blinds.
- Blind token graphics, palettes, and colors.

Not implemented:

- Most boss blind gameplay effects. Hand restrictions, face-down effects, money drain, dedicated debuff visuals, and showdown behavior are still pending. See `docs/specs/boss-blind-effects.md`.

## Shop Architecture

Shop code currently lives in `source/game.c`.

Current assumptions:

- Shop uses typed `ShopItem` wrappers. Item kinds are `SHOP_ITEM_JOKER` and `SHOP_ITEM_PACK` (Buffoon, Celestial, Arcana, and first-pass Standard for now). Pack shop items use dedicated pack preview sprites (`joker == NULL`) and store `PackType`/`PackSize`.
- Arcana Pack targeting builds temporary `CardObject` views over persistent run `Card` pointers from deck/discard/hand, then destroys only the temporary wrappers after apply/cancel.
- Standard Pack choices build generated ordinary `Card` options and temporary `CardObject` views. Chosen cards transfer into discard-pile ownership so they enter future deck shuffles; the temporary view is detached before cleanup. Unchosen generated cards are destroyed, and duplicates are allowed for this first pass.
- `MAX_SHOP_JOKERS` is 2.
- `MAX_SHOP_PACKS` is 2, displayed side by side in the lower-right pack area.
- Shop items are stored as `ShopItem*` in `_shop_items_list`.
- Buying a pack transitions to `GAME_STATE_PACK_OPEN` without consuming the blind. `_shop_paused_for_pack` causes `game_shop_on_exit` to skip teardown so the shop resumes cleanly when the pack-open state finishes. `increment_blind(BLIND_STATE_DEFEATED)` is called only on the real shop -> blind-select transition (the `GAME_SHOP_MAX` path inside `game_shop_on_update`), not in `game_shop_on_exit`.
- Top shop row has "next round" at selection x=0, then shop jokers at x>=1.
- Shop navigation has custom routing because top-row x=0 is `Next Round`, while pack-row x=0 is the left pack; keep `Next Round`/`Reroll` as a left-side vertical pair and keep joker/pack item columns aligned separately.
- Owned joker row supports selling and swapping.
- Reroll row has one reroll button.

Important functions:

- `game_shop_create_items()`
- `game_shop_get_rand_available_joker_id()`
- `game_shop_buy_joker()`
- `game_shop_reroll()`
- `game_shop_process_user_input()`
- `game_shop_on_exit()`

Remaining generic shop expansion work is specified in `docs/specs/generic-shop-items.md`.

## UI and Selection Architecture

Files:

- `include/selection_grid.h`
- `source/selection_grid.c`
- `include/button.h`
- `source/button.c`
- `include/game/common_ui.h`
- `source/game/common_ui.c`
- `include/graphic_utils.h`
- `source/graphic_utils.c`

Selection:

- `SelectionGrid` has rows with callbacks for row size, selection changed, and key transit.
- Playing state uses rows for owned jokers, hand cards, and bottom buttons.
- Shop uses rows for owned jokers, shop top row, and reroll row.

Buttons:

- `Button` stores palette IDs, callback, and optional enabled predicate.
- Button visuals are palette-highlight based.

Background/UI:

- `change_background()` currently delegates to `change_background_legacy()`.
- `common_ui` is a compatibility layer for future refactor.
- Most background switching and panel animation still lives in `source/game.c`.

Text:

- TTE is initialized in `source/main.c`.
- Text rectangles are defined as `Rect` constants in `source/game.c`.
- Helper functions in `graphic_utils` handle screenblock copies, text alignment, and number truncation.

## Graphics Architecture

Graphics source:

- `graphics/*.png`
- `graphics/*.grit`

Generated graphics headers are emitted into `build/` during build.

Cards:

- Card sprites come from `deck_gfx`.
- `source/card.c` maps suit/rank to tile offsets.
- Enhancement visuals mutate the per-card copied OBJ tile memory after the base card copy. This avoids extra overlay sprites and keeps movement, sorting, scoring, and Arcana target views on the existing `CardObject` path.

Jokers:

- Multiple `joker_gfx*` spritesheets.
- ID-to-spritesheet mapping in `source/joker.c`.

Blinds:

- Multiple `blind_gfx*` spritesheets.
- Blind type to spritesheet mapping in `source/blind.c`.

Backgrounds:

- Main gameplay background.
- Card-playing/selecting background.
- Shop background.
- Blind-select background.
- Main-menu background.
- Affine background.

## Audio Architecture

Files:

- `include/audio_utils.h`
- `source/audio_utils.c`
- `audio/*`

Maxmod setup happens in `source/main.c`.

`play_sfx(id, rate, volume)` is a thin wrapper around `mmEffectEx`.

Current audio includes main theme and card/button/scoring effects. Some dedicated money/reward sound effects are TODO.

## Utility Modules

Important general-purpose modules:

- `list`: doubly linked list and iterator.
- `pool`: static pool allocator.
- `bitset`: bitset and iterator.
- `sprite`: sprite object movement, transforms, focus, shake.
- `util`: numeric helpers, protected math, formatting.
- `graphic_utils`: rectangles, background copies, text layout, palette/text helpers.

Host-side tests exist for some utility modules under `tests/`.

## Tests

Test directories:

- `tests/list`
- `tests/pool`
- `tests/bitset`
- `tests/util`

`tests/run_tests.sh` runs the host tests. These tests cover low-level utilities, not gameplay systems.

Gameplay systems currently lack automated tests. For new pure logic, prefer adding host-side tests where possible. For hardware/UI behavior, isolate pure helpers first and manually verify on emulator/hardware as needed.

Use the `Build and Test Commands` section as the source of truth for command syntax.

## Debugging Guide

Common symptoms and where to look:

- Game does not advance past splash: `source/splash_screen.c`, `game_change_state()`, key polling in `source/main.c`.
- Main menu starts but play does nothing: `game_main_menu_on_update()`, `game_start()`, main-menu selection constants.
- Cards do not draw or vanish incorrectly: `game_playing_process_card_draw()`, `card_draw()`, `cards_in_hand_update_loop()`, card stack globals.
- Card selection maps to the wrong card: `hand_sel_idx_to_card_idx()`, hand draw direction, selection grid x values.
- Played hand scores wrong hand type: `set_hand()`, `compute_contained_hand_types()`, `compute_hand_type()`, `source/hand_analysis.c`.
- Scoring animation stalls: `play_state`, `timer`, `played_cards_update_loop()`, `PLAY_ENDING`, `PLAY_ENDED`.
- Joker does not trigger: check its event gate in `source/joker_effects.c`, then the relevant dispatch point in `source/game.c`.
- Joker crashes on non-card events: inspect `joker_object_score()` for null-card handling.
- Joker sprite/palette is wrong: ID-to-spritesheet mapping and palette allocation in `source/joker.c`.
- Blind token/color is wrong: `source/blind.c`, `apply_blind_tiles()`, `apply_blind_colors()`, `blind_get_color()`.
- Boss blind has no gameplay effect: expected for most/current bosses; implement via `docs/specs/boss-blind-effects.md`.
- Shop item generation is wrong: `_avail_jokers_bitset`, `game_shop_create_items()`, `game_shop_get_rand_available_joker_id()`.
- Reroll/selling corrupts joker availability: `set_shop_joker_avail()`, `remove_owned_joker()`, `game_shop_on_exit()`.
- Text is misplaced or not cleared: rect constants in `source/game.c`, TTE erase calls, `graphic_utils` alignment helpers.
- Background/panel animation looks offset: screenblock `Rect` constants, tile-vs-pixel units, `main_bg_se_*` helpers.
- Audio effect missing: sound ID in generated `soundbank.h`, `play_sfx()`, Maxmod initialization in `source/main.c`.

## Roadmap Specs

Detailed specs for upcoming work live in `docs/specs/`:

- `joker-event-hooks.md`
- `boss-blind-effects.md`
- `planet-cards-and-hand-levels.md`
- `booster-packs.md`
- `playing-card-modifiers.md`
- `tarot-cards.md`
- `generic-shop-items.md`
- `vouchers.md`
- `deck-selection-and-stakes.md`
- `save-meta-and-utility-ui.md`

Recommended implementation order:

1. Joker event hooks.
2. Boss blind effects.
3. Planet cards and hand levels.
4. Booster packs.
5. Playing card modifiers.
6. Tarot cards.
7. Generic shop items.
8. Vouchers.
9. Deck selection and stakes.
10. Save/meta/utility UI.

## Practical Coding Guidance

- Read `source/game.c` carefully before changing gameplay. It is large, but it owns most state transitions and UI animation timing.
- Use existing state/substate patterns instead of adding ad hoc loops.
- Keep GBA constraints in mind: avoid heap-heavy designs, excessive per-frame work, and large structs in hot arrays.
- Prefer static tables for game content such as jokers, blinds, planets, decks, vouchers, and packs.
- Do not assume `GameVariables` contains real state yet; it is WIP.
- When adding a new feature, decide whether it is run state, round state, hand state, card state, or UI-only state.
- Be careful with sprite ownership. Destroying a `CardObject` or `JokerObject` usually also destroys its sprite wrapper.
- Be careful with joker list mutation while iterating. Existing code uses `ListItr` and sometimes removes current nodes.
- Preserve palette bank assumptions for cards, jokers, and blinds.
- Avoid broad refactors mixed with content additions unless the spec requires it.
- If adding new files, update build assumptions only if needed. The Makefile includes all `*.c` in `source` and `source/game`.
- Keep comments short and useful; many timing constants and tile rects are already named in `source/game.c`.

## Common Sharp Edges

- Many constants are pixel/tile/screenblock-specific. Verify units before moving UI code.
- `timer` is reused by state/substate transitions; resetting it changes animation timing.
- `FRAMES(x)` scales timings by `game_speed`.
- `selection_x` and `selection_y` are older globals; newer flows often use `SelectionGrid`.
- Cards in hand are drawn right-to-left, so `hand_sel_idx_to_card_idx()` converts selection index to hand array index.
- Sorting/reordering cards destroys and recreates sprites to preserve layers.
- Current deck max-size calculation is tailored to current 52-card/no-modifier assumptions.
- Joker copy effects need care to avoid Blueprint/Brainstorm loops.
- Suit-debuff blinds reuse `card_has_suit_for_scoring()`, so Wild cards are treated as debuffed by every suit boss.
- Shop generation currently covers jokers, Buffoon Packs, Celestial Packs, first-pass Arcana Packs, and first-pass Standard Packs, even though the storage/buy/reroll path is typed for broader shop families.
- Main menu supports the normal play path, an enhanced-opening-hand debug start, and a shop-testing shortcut. Other menu paths remain unimplemented.
- `PAUSE_GAME` is now implemented as a real pause menu (`GAME_STATE_PAUSE`). `PEEK_DECK` is bound to `START` during `HAND_SELECT`, blind selection, and the shop; it opens the Pause Menu instead of Deck View directly. The debug Planet-upgrade shortcut remains `SELECT+START`.
- Modal menus that consume `A` (e.g., Pause Menu) may leak an `A`-release into the hand-selection row when closing. Resume suppresses the next `SELECT_CARD` release explicitly via `pause_menu_suppress_a_release` to avoid unintended card selection.

## Where To Start For Common Tasks

Add a new joker:

1. Add effect function declaration and implementation in `source/joker_effects.c`.
2. Add registry entry in `joker_registry[]`.
3. Ensure sprite mapping in `source/joker.c` covers the new ID and spritesheet.
4. Add graphics files and update `include/def_joker_gfx_table.h` if needed.
5. Add tests for pure effect logic if feasible.

Add a boss blind effect:

1. Start in `include/blind.h` and `source/blind.c`.
2. Add effect metadata/helper functions.
3. Apply effect in `source/game.c` at blind select/round init/scoring/play validation.
4. Reset effect state on round end.

Add a new game state:

1. Add row to `include/def_state_info_table.h`.
2. Add forward declarations in `source/game.c`.
3. Implement `on_init`, `on_update`, and `on_exit`.
4. Call `game_change_state()` from an existing transition.

Add a new shop item type:

1. Start from the existing `ShopItem` wrapper and `_shop_items_list`.
2. Extend item-specific generation, buy, cleanup, and availability behavior.
3. Keep existing joker and Buffoon Pack behavior working before adding new item content.

Add card modifiers:

1. Extend `Card` in `include/card.h`.
2. Initialize defaults in `card_new()`.
3. Add helper APIs in `source/card.c`.
4. Integrate scoring in `source/game.c`.
5. Update hand analysis only for modifiers that affect hand formation.

<!-- gortex:communities:start -->
<!-- gortex:skills:start -->
## Community Skills

| Area | Description | Skill |
|------|-------------|-------|
| Source | 30 symbols | `/gortex-source` |
| Source | 27 symbols | `/gortex-source` |
| Source | 12 symbols | `/gortex-source` |
| Pack | 11 symbols | `/gortex-pack` |
| Source | 9 symbols | `/gortex-source` |
| Source | 9 symbols | `/gortex-source` |
| Source | 8 symbols | `/gortex-source` |
| Include | 8 symbols | `/gortex-include` |
| Source | 8 symbols | `/gortex-source` |
| Include | 7 symbols | `/gortex-include` |
| Source | 7 symbols | `/gortex-source` |
| Include | 7 symbols | `/gortex-include` |
| Doxygen Awesome | 7 symbols | `/gortex-doxygen-awesome` |
| Include | 7 symbols | `/gortex-include` |
| Source | 6 symbols | `/gortex-source` |
| Source | 6 symbols | `/gortex-source` |
| Source | 6 symbols | `/gortex-source` |
| Source | 6 symbols | `/gortex-source` |
| Include | 6 symbols | `/gortex-include` |
| Source | 6 symbols | `/gortex-source` |
<!-- gortex:skills:end -->

<!-- gortex:communities:end -->
