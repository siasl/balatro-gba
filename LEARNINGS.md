# Learnings

`LEARNINGS.md` is for durable engineering wisdom that should survive refactors and help future work across this project. It is not a substitute for architecture docs or code comments.

Use the scope ladder when deciding where a new insight belongs:

- Repo-wide and durable: put it in `LEARNINGS.md`.
- Current architecture, state flow, feature scope, or roadmap policy: put it in `AGENTS.md`, `FEATURE_STATUS.md`, or `docs/specs/`.
- Symbol-local contract: put it in a code comment/docblock near the function, type, table, or macro.
- Naming/API smell: prefer renaming or reshaping the API over adding prose.
- Quick test: if it remains true after renaming modules and shipping new features, it probably belongs here.

## Engineering Discipline

- Do not guess; inspect first. This codebase has many frame-timing, tile, palette, and state-machine details that are easy to misremember.
- Warnings are defects. The ROM build uses `-Werror`, so code that warns is code that does not ship.
- Recover intent before deleting code. Dead-looking constants, copies, sprite resets, or magic tile moves may preserve a hardware/layout invariant.
- Fix prerequisites cleanly. If feature X needs state model Y first, implement Y intentionally rather than hiding the dependency behind special cases.
- Generalize local fixes into pattern audits. If one sprite/list/timer bug exists, scan nearby call paths that follow the same pattern.
- Prefer source-derived truth over README-derived assumptions when behavior matters. Docs can lag; code decides what the ROM does.
- Treat generated files as outputs. Do not patch `build/` artifacts by hand; update source, graphics, audio, or scripts instead.

## GBA and Performance Constraints

- The game is frame-driven. Any long-running work in the frame loop can become visible stutter.
- Per-frame logic should be bounded and predictable. Avoid scans that scale with future deck sizes unless they are intentionally amortized.
- Prefer small static tables and fixed-size arrays where feasible; dynamic behavior should still have explicit capacity rules.
- Be careful with integer sizes. Score/chip/mult math already uses protected helpers because overflow is plausible.
- Pixel, tile, and screenblock units are not interchangeable. Verify units before moving UI rectangles or sprite positions.
- Palette banks are scarce shared state. Card, joker, blind, background, and text palette assumptions must be preserved.
- Generated graphics/audio headers are build products. If a symbol is missing, update the asset table/source asset and rebuild.
- Large save/restore buffers should live in EWRAM (`EWRAM_DATA`), not default IWRAM. A single 32x32 text screen snapshot is 2 KB; putting it in IWRAM can starve the GBA stack and produce launch-time invalid jumps.

## State Machine and Timing

- `game_change_state()` resets `timer`; changing transition timing can alter animations and scoring.
- Substates are part of the state contract. Shop, blind select, and round end rely on substate sequences, not just top-level states.
- `FRAMES(x)` scales timings by `game_speed`; direct timer comparisons intentionally ignore or honor speed depending on context.
- Add new flows as explicit states/substates when they have UI, animation, or input phases.
- Do not block inside update functions. Advance one frame at a time through state.
- Keep state reset and state transition code close. Bugs often come from stale static variables or lists surviving into a new run/round.
- Modal utility views that return to an active round need a deliberate return path. Re-entering `GAME_STATE_PLAYING` through the normal state init path will re-run `game_round_on_init()` and can shuffle/recreate round presentation instead of resuming the live hand.
- Temporary targeting flows inside an existing state still need their own substate and cleanup path. Clear any borrowed card selections/focus on cancel, apply, and exit so later gameplay does not inherit UI-only selection state.

## Ownership and Memory

- `CardObject` owns a `SpriteObject`, but the underlying `Card` can move between deck/hand/played/discard ownership paths.
- Generated pack-option `Card` objects need an explicit transfer point. For Standard Packs, the pack owns generated cards until selection; a chosen card is detached from its temporary `CardObject` and transferred to discard-pile ownership, while unchosen generated cards are destroyed during pack cleanup.
- `JokerObject` owns its `Joker` and sprite wrapper; selling, expiring, and shop cleanup must avoid double-destroy.
- List mutation during iteration must use iterator-aware APIs or a carefully staged removal.
- Availability bitsets are ownership-adjacent state. When a joker moves between shop, owned, sold, and destroyed states, update availability deliberately.
- Sprite layer order is gameplay UI state. Reordering cards may require destroying and recreating sprites, not just swapping pointers.

## Data Modeling

- Keep run state, round state, hand state, card state, and UI-only state conceptually separate, even while many variables live in `source/game.c`.
- Do not assume `GameVariables` is useful yet; it is intentionally empty WIP scaffolding.
- Add model fields before behavior that needs them. For example, card enhancements require persistent `Card` fields, not temporary UI flags.
- Use table-driven registries for content. Jokers, blinds, hand values, planets, vouchers, decks, and packs should be data first and switch logic second.
- Stable IDs matter. Joker IDs are registry indexes and sprite mapping inputs; inserting in the middle has consequences.
- Avoid encoding game semantics in rendering state. A card being tinted or raised is not a reliable source of truth.

## Cards, Hands, and Scoring

- Hand selection order is visually reversed from the hand array. Always use the selection-to-card conversion helper.
- Hand detection and scoring-card selection are separate concepts. A hand can contain a pattern, but only some played cards may score.
- Effects that alter hand recognition, such as Shortcut/Four Fingers/Wild Cards, belong in hand-analysis helpers, not scattered scoring checks.
- Effects that alter card value or score contribution belong in the scoring pipeline, not hand detection.
- Scored modifiers that mutate persistent card state (e.g., Glass breaking) must refresh the card sprite if the card is still visible, or the visual will lag behind the data.
- Retrigger effects are ordering-sensitive. Preserve the distinction between card-scored and card-scored-end events.
- Non-card joker events must be null-card safe. Do not pass through code that blindly dereferences `card_object->card`.

## Jokers

- Joker effect functions should be event-gated first. Return no effect for unrelated events.
- `scoring_state` is per-hand/per-scoring transient state; `persistent_state` survives across hands while the joker exists.
- Copy jokers need loop protection. Blueprint/Brainstorm chains can become cycles or self-copying paths.
- Expiring jokers are removed through animation-aware paths; immediate deletion can corrupt visual order or list iteration.
- A joker's passive effect may be implemented outside the effect function when it changes global interpretation, such as Pareidolia, Shortcut, and Four Fingers.
- Adding a joker is not just adding an effect. Check registry entry, sprite mapping, asset table, availability behavior, and tests/debug hooks.

## Blinds

- Blind token data and blind gameplay effects are different layers. Existing blind graphics do not imply gameplay behavior exists.
- Boss blind effects should initialize on blind selection/round start and clean up on round end.
- Debuffs should have an explicit source of truth separate from visuals.
- Suit-debuff helpers intentionally reuse `card_has_suit_for_scoring()`, so Wild cards count as debuffed for every suit boss unless that policy is changed deliberately.
- Score requirement modifiers should live in blind helpers, not ad hoc score comparisons.
- Skipping a blind awards a Tag (see `include/tag.h`). Money tags resolve at skip time; tags that mutate the next shop are pushed onto a pending queue and drained inside `game_shop_create_items()`. Reroll re-enters that function, so any "next shop" tag must be one-shot — drained on the first generation of the visit, not re-applied on reroll — or it will silently re-discount items.

## Shop and Economy

- The shop now stores typed `ShopItem` wrappers. New shop content should extend the wrapper instead of reintroducing joker-only paths.
- If a shop item is removed while temporarily leaving the shop, reseed the `SelectionGrid` through the normal selection-change callback before accepting input again. Stale selections can leave focus/highlights wrong and route actions to missing items.
- Reroll has two responsibilities: destroy current shop objects and restore unbought items to their availability pools.
- Buying a joker removes it from shop ownership and transfers it to owned ownership.
- Selling a joker changes money, restores availability, removes ownership hooks, and starts a discard animation.
- Interest, hand rewards, and blind rewards are currently fixed logic; future modifiers should route through explicit run modifiers rather than scattered constants.

## UI, Graphics, and Text

- Text erasure is as important as text drawing. TTE does not automatically clear old longer strings.
- Button highlights are often palette writes. Palette reuse can make an innocent color change affect multiple UI elements.
- Playing-card enhancement visuals should prefer mutating the copied per-card OBJ tile slot before adding separate overlay sprites. The card path already recreates tiles for hand, played, discard, and Arcana target views, while extra sprites would spend scarce `SpriteObject`, affine, OAM-layer, and cleanup capacity.
- Background panel animations often copy screenblock rectangles. Off-by-one tile errors are easy and visible.
- Shop popup art is animated by copying 8x8 screenblock tiles. Keep animated outer panel edges aligned to tile rows/columns, and update the shop-specific animation rect when the PNG gains or loses tile columns.
- If a PNG is restored with an older timestamp than its generated `build/*.s` output, `make` may reuse stale generated graphics. Run `make clean` or `touch` the PNG before rebuilding.
- UI state should not rely only on global `selection_x`/`selection_y` when a `SelectionGrid` row can own the interaction.
- For new UI, define stable rectangles/points with names before writing magic coordinate code.

## Testing and Validation

- Host tests are best for pure utility and model logic. Add helpers that can be tested without the GBA runtime.
- Gameplay behavior needs manual/emulator verification unless it has been isolated into pure functions.
- Test stateful transitions at their boundaries: before event, after event, after cleanup.
- For content registries, test counts, ID mappings, and generated availability where possible.
- For scoring changes, test both effect-positive and effect-negative paths.
- Build verification matters because warnings fail and generated symbols catch asset/table mistakes.

## Documentation

- `AGENTS.md` should tell future agents where things are and how to work safely.
- `FEATURE_STATUS.md` should describe current implementation status, not future hopes.
- `docs/specs/` should hold implementation plans for future systems.
- Code comments should document invariants, ownership, ordering, and hardware constraints.
- If a lesson is learned through debugging pain, write it down while the context is fresh.
