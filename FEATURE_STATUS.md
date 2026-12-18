# Balatro-GBA Feature Status

This document summarizes what is currently implemented in this Game Boy Advance demake and what is not yet implemented. It is based on the current repository contents, especially the game state flow in `source/game.c`, card and hand logic in `source/card.c` and `source/hand_analysis.c`, blind data in `source/blind.c`, joker behavior in `source/joker.c` and `source/joker_effects.c`, and public TODO comments in headers and source files.

The project is best described as a playable minimal Balatro-style run loop rather than a full Balatro port. Core poker-hand play, scoring, blinds, cashout, a typed-item shop with joker, voucher, Buffoon, Celestial, first-pass Arcana Pack, and first-pass Standard Pack support, and a subset of jokers are present. Most higher-level Balatro systems such as deck variants, consumable inventory, Spectral packs, full blind behavior, collection/meta systems, and menus beyond starting/restarting are not present yet.

## High-Level Status

| Area | Status | Notes |
| --- | --- | --- |
| Boot and splash flow | Implemented | Disclaimer splash screen, timed/keypress skip, and looping main theme after splash. |
| Main menu | Partially implemented | Main menu background and animated ace are implemented. Normal run start, an enhanced-opening-hand debug start, and a shop-testing shortcut are active. |
| Run loop | Implemented | Start run, select blind, play round, score, cash out, visit shop, advance blinds/antes, win or lose. |
| Card play | Implemented | Standard 52-card deck, draw, select up to 5 cards, inspect focused cards with L, play, discard, refill hand, sort by rank/suit, reorder cards by holding A. |
| Poker hand detection | Implemented | High Card through Flush Five are represented; hand values are now level-aware and reset per run. |
| Scoring pipeline | Implemented | Base/current hand chips/mult, individual scoring-card chips, joker scoring phases, score accumulation animation, win/lose check. |
| Blinds | Partially implemented | Small, Big, Boss, and Showdown blind tokens/rewards/requirements exist. Wall/Vessel score requirements, Water/Needle round limits, suit-debuff scoring for Club/Goad/Head/Window, and Eye/Mouth/Psychic hand-restriction validation are wired. |
| Shop | Partially implemented | Shop generation/storage now uses a typed shop-item wrapper. The shop shows two joker offer slots, one first-pass voucher slot, plus a separate visible Buffoon/Celestial/Arcana/Standard Pack area; consumable inventory and other item families are pending. |
| Economy | Partially implemented | Money, blind rewards, remaining-hand rewards, interest, joker/pack/voucher prices, voucher price discounts, sell values, and reroll costs are implemented. No debt/credit-card behavior. |
| Tags | Partially implemented | First-pass Tag system awards Investment/Handy/Garbage/Coupon when Small or Big Blind is skipped; money tags pay on skip and Coupon makes every item in the next generated shop free. Other tags are not implemented. |
| Jokers | Partially implemented | 53 joker registry entries exist, with many working effects. Most Balatro jokers are absent. |
| Joker editions | Not implemented | Edition constants and price deltas exist, but new jokers are always base edition and edition effects are not applied. |
| Playing card modifiers | Partially implemented | Cards store enhancement, edition, and seal fields. Bonus, Mult, Steel, Gold, Glass, and Wild have helper/scoring support. Arcana Tarots can acquire those enhancements immediately. Bonus, Mult, Wild, Glass, Steel, and Gold have first-pass recolor visuals; editions/seals and Stone/Lucky behavior are not implemented. |
| Consumables | Partially implemented | Planet-to-hand mapping, hand-level upgrade helpers, real Planet acquisition through Celestial Packs, and immediate-use Tarot acquisition through Arcana Packs are implemented. Justice (Glass) is now enabled alongside Empress, Hierophant, Lovers, Chariot, and Devil. There is no consumable inventory. |
| Packs | Partially implemented | Buffoon, Celestial, Arcana, and Standard Packs are wired through the pack data model, `GAME_STATE_PACK_OPEN`, and shop-slot integration. Buffoon choices offer jokers; Celestial choices offer distinct Planet card sprites; Arcana shows randomized recipient playing-card views and distinct Tarot card sprites together; Standard choices offer playing cards with base-game modifier rates shown with temporary card views. Spectral packs and full tooltips are not implemented. |
| Deck/back selection | Not implemented | Runs start with a basic 52-card deck with Red Deck-style hand/discard counts; first-pass Standard Packs can add duplicate cards during a run. |
| Antes | Implemented through Ante 8 | Ante target is `MAX_ANTE` 8. Endless mode is intentionally not implemented. |
| Audio | Implemented | Main theme and several sound effects for card actions, buttons, scoring, chips, mult, xmult, and pop transitions. Some specific money/reward sounds are TODO. |
| Graphics/UI | Implemented for current loop | Backgrounds, card sprites, joker sprites, blind tokens, text UI, animated panels, shop lights, score flames, and affine background are present. |
| Save/progression | Not implemented | No persistent save, unlocks, collection, stats, profiles, settings, or seed input UI. |
| Pause/deck peek | Implemented | Pause Menu opens during active-round `HAND_SELECT` with `START`, offering Resume, Deck View, and Restart Run. Deck View is still reachable from the deck-row `A` button and through the Pause Menu. The debug Planet-upgrade shortcut remains `SELECT+START` during hand selection. |
| Tests | Partially implemented | Unit tests exist for utility modules plus pure blind, hand-level, and card-modifier helper logic. Most gameplay state/UI flow is still not covered by tests. |

## Implemented Gameplay Flow

- Disclaimer splash screen with countdown and key skip.
- Main menu with animated ace card, normal run start, an enhanced-opening-hand debug start, and a shop-testing shortcut.
- Run initialization with:
  - 52 standard cards.
  - Starting ante 1.
  - Starting money $4.
  - 4 hands and 4 discards.
  - Score reset to 0.
- Blind selection screen with three blind tokens per ante:
  - Small Blind.
  - Big Blind.
  - One rolled Boss Blind.
- Small and Big Blinds can be skipped.
- Selecting a blind starts a round and increments the displayed round count.
- Round play supports:
  - Drawing up to hand size 8.
  - Selecting/deselecting cards.
  - Playing selected cards.
  - Discarding selected cards.
  - Sorting by rank or suit.
  - Inspecting the focused hand card's enhancement and modifier text with L.
  - Moving/reordering held cards.
  - Moving/reordering held jokers.
  - Deck View with `START` during hand selection; closes with `B` or `START` and returns to the live round without consuming an action.
  - Debug `SELECT+START` shortcut during hand selection to apply the current hand's matching Planet upgrade.
- Round end supports:
  - Blind completion check.
  - Loss when out of hands and below required score.
  - Win after beating Ante 8.
  - Cashout panel and confirmation.
  - Blind reward, remaining hand reward, interest reward, and held Gold Card payout.
  - Resetting hands, discards, and score for the next blind.
- Shop supports:
  - Two joker offer slots plus one separate Buffoon, Celestial, Arcana, or Standard Pack area.
  - Random joker selection from currently available jokers.
  - Rarity-weighted joker rolling.
  - Buying jokers if there is room and enough money.
  - Buying Buffoon Packs, opening joker options, then returning to the same shop visit without consuming the blind.
  - Buying Celestial Packs, choosing from distinct Planet card sprites, immediately upgrading the matching hand level, then returning to the same shop visit without consuming the blind.
  - Buying Arcana Packs, choosing from distinct Tarot card sprite options, selecting required temporary card targets backed by run `Card` pointers, immediately applying the card enhancement, then returning to the same shop visit.
  - Buying Standard Packs, choosing playing-card options rendered with existing card sprites/temporary card views, adding chosen cards to the discard pile for future shuffles, then returning to the same shop visit.
  - Skipping an open pack with the pack-open skip button or shortcut keys.
  - Selling owned jokers for half value.
  - Rerolling shop items with increasing reroll cost.
  - Returning unbought shop/pack-preview jokers to the available pool when leaving.
  - Next Round button.
- Game-over and win states support:
  - Animated dialog.
  - New-run button behavior using A.
  - Clearing owned/run data and restarting.

## Implemented Card and Hand Systems

- Standard suits and ranks:
  - Diamonds, Clubs, Hearts, Spades.
  - Two through Ace.
- Card value scoring:
  - Number cards score face value.
  - Face cards score 10.
  - Aces score 11.
- Maximum selected cards: 5.
- Maximum hand size constant: 16.
- Current default hand size: 8.
- Current default deck size: 52.
- Current maximum owned joker slots: 5.
- Implemented hand types and starting level values:

| Hand | Chips | Mult |
| --- | ---: | ---: |
| High Card | 5 | 1 |
| Pair | 10 | 2 |
| Two Pair | 20 | 2 |
| Three of a Kind | 30 | 3 |
| Straight | 30 | 4 |
| Flush | 35 | 4 |
| Full House | 40 | 4 |
| Four of a Kind | 60 | 7 |
| Straight Flush | 100 | 8 |
| Royal Flush | 100 | 8 |
| Five of a Kind | 120 | 12 |
| Flush House | 140 | 14 |
| Flush Five | 160 | 16 |

- Hand levels:
  - Each hand starts a new run at level 1, except `NONE`.
  - Current chips/mult are stored in `source/hand_levels.c`.
  - Planet mapping, display-name lookup, and upgrade helpers exist.
  - Celestial Pack Planet choices apply hand-level upgrades immediately and do not create held consumable cards.
  - Royal Flush uses the Straight Flush upgrade path while retaining its display name.
- Hand analysis supports:
  - N-of-a-kind detection.
  - Two pair.
  - Full house.
  - Straights, including ace-low straights.
  - Flushes.
  - Wild Card suit matching for flush detection.
  - Shortcut-style straight detection when the Shortcut joker is owned.
  - Four Fingers-style 4-card straight/flush thresholds when Four Fingers is owned.
  - Identifying which played cards actually score for the selected hand type.

## Implemented Scoring Pipeline

The scoring pipeline is state-based and includes:

- Base hand chip/mult setup when selecting cards.
- Transition from hand row to played-card row.
- Determining scoring cards within the played hand.
- Scoring individual cards.
- Joker event phases:
  - On joker created.
  - On hand played.
  - On card scored.
  - On card scored end/retrigger.
  - On card held.
  - Independent joker scoring.
  - On hand scored end.
  - On hand discarded.
  - On blind selected.
  - On round end.
- Score display truncation/suffixing for large numbers.
- Protected add/multiply helpers to reduce overflow risk.
- Chips and mult display updates.
- Temporary hand score display.
- Animated transfer from temporary score into round score.
- Score flame animation when current chips times mult can beat the blind.

Non-card joker events are dispatched immediately without a dedicated animation substate. Current joker effects mostly ignore these events, but the null-card-safe plumbing exists for future jokers.

## Implemented Blinds

Implemented blind infrastructure:

- Small Blind.
- Big Blind.
- Boss Blind list.
- Showdown Blind list.
- Blind token graphics and palette handling.
- Blind requirements by ante.
- Blind rewards.
- Blind effect metadata for score multipliers, discard limits, hand limits, and suit debuffs.
- Wall and Vessel requirements are effect-aware.
- Water starts the selected round with zero discards.
- Needle starts the selected round with one hand.
- The Eye rejects repeat hand types within the round.
- The Mouth locks the round to the first played hand type.
- The Psychic requires playing exactly 5 cards.
- Club, Goad, Head, and Window debuff matching suits during scoring.
- Debuffed cards still participate in hand formation, but they add no card chips and do not fire card-scored/card-scored-end joker events.
- Random boss/showdown blind rolling from unbeaten lists.
- Marking boss/showdown blinds as beaten.
- Boss blind token colors and background color theming.

Defined blind types:

- Small, Big.
- Bosses: Hook, Ox, House, Wall, Wheel, Arm, Club, Fish, Psychic, Goad, Water, Window, Manacle, Eye, Mouth, Plant, Serpent, Pillar, Needle, Head, Tooth, Flint, Mark.
- Showdowns: Acorn, Leaf, Vessel, Heart, Bell.

Not implemented for blinds:

- Most boss blind gameplay effects. Hand restrictions, card flipping, money drain, showdown-specific mechanics, and dedicated debuff visuals are still not implemented.
- Tags/rewards from skipping blinds.
- Blind preview details beyond requirement and reward.

## Implemented Jokers

The current joker registry contains 53 entries, IDs 0 through 52. These can appear in the shop, be bought, sold, reordered, score effects, and use joker sprites.

Implemented joker registry entries:

| ID | Joker | Status |
| ---: | --- | --- |
| 0 | Joker | Implemented: +Mult independent effect. |
| 1 | Abstract Joker | Implemented: +Mult per owned joker. |
| 2 | Half Joker | Implemented: +Mult for hands of 3 or fewer played cards. |
| 3 | Misprint | Implemented: random +Mult. |
| 4 | Scary Face | Implemented: +Chips on scored face cards. |
| 5 | Sock and Buskin | Implemented: retriggers scored face cards. |
| 6 | Acrobat | Implemented: XMult on final hand. |
| 7 | Fibonacci | Implemented: +Mult on A, 2, 3, 5, 8. |
| 8 | Scholar | Implemented: +Chips/+Mult on scored aces. |
| 9 | Crafty Joker | Implemented: +Chips on flush hands. |
| 10 | Droll Joker | Implemented: +Mult on flush hands. |
| 11 | Raised Fist | Implemented: held-card +Mult based on lowest card value. |
| 12 | Reserved Parking | Implemented: held face-card money chance. |
| 13 | Business Card | Implemented: scored face-card money chance. |
| 14 | Hanging Chad | Implemented: first scoring-card retriggers. |
| 15 | Joker Stencil | Implemented: XMult based on empty joker slots and Stencils. |
| 16 | Banner | Implemented: +Chips from remaining discards. |
| 17 | Shoot the Moon | Implemented: held queens give +Mult. |
| 18 | Greedy Joker | Implemented: diamonds give +Mult. |
| 19 | Lusty Joker | Implemented: hearts give +Mult. |
| 20 | Wrathful Joker | Implemented: spades give +Mult. |
| 21 | Gluttonous Joker | Implemented: clubs give +Mult. |
| 22 | Crazy Joker | Implemented: +Mult on straights. |
| 23 | Mad Joker | Implemented: +Mult on two pair. |
| 24 | Clever Joker | Implemented: +Chips on two pair. |
| 25 | Devious Joker | Implemented: +Chips on straights. |
| 26 | Even Steven | Implemented: even-numbered scored cards give +Mult. |
| 27 | Blackboard | Implemented: XMult if held hand contains only spades/clubs. |
| 28 | Mystic Summit | Implemented: +Mult with no discards remaining. |
| 29 | Walkie Talkie | Implemented: +Chips/+Mult on scored 10s and 4s. |
| 30 | Zany Joker | Implemented: +Mult on three of a kind. |
| 31 | Wily Joker | Implemented: +Chips on three of a kind. |
| 32 | Sly Joker | Implemented: +Chips on pair. |
| 33 | Jolly Joker | Implemented: +Mult on pair. |
| 34 | Blue Joker | Implemented: +Chips based on deck size. |
| 35 | Odd Todd | Implemented: +Chips on odd-valued scored cards. |
| 36 | The Duo | Implemented: XMult on pair. |
| 37 | The Trio | Implemented: XMult on three of a kind. |
| 38 | The Order | Implemented: XMult on straight. |
| 39 | The Tribe | Implemented: XMult on flush. |
| 40 | The Family | Implemented: XMult on four of a kind. |
| 41 | Brainstorm | Implemented: copies first joker, with loop protection. |
| 42 | Smiley Face | Implemented: +Mult on scored face cards. |
| 43 | Bull | Implemented: +Chips from current money. |
| 44 | Photograph | Implemented: first scored face card gives XMult. |
| 45 | Hack | Implemented: retriggers scored 2, 3, 4, and 5. |
| 46 | Pareidolia | Partially implemented: makes all cards count as face cards, but has no direct scoring effect. |
| 47 | Bootstraps | Implemented: +Mult from money. |
| 48 | Shortcut | Partially implemented: changes straight detection, but has no direct scoring effect. |
| 49 | Dusk | Implemented: retriggers cards on final hand. |
| 50 | Four Fingers | Partially implemented: changes straight/flush size to 4, but has no direct scoring effect. |
| 51 | Seltzer | Implemented: retriggers cards for limited hands, then expires. |
| 52 | Blueprint | Implemented: copies next joker, with copy-chain handling. |

Joker framework features implemented:

- Joker sprite loading from multiple spritesheets.
- Palette bank allocation and reuse for joker sprites.
- Owned joker list.
- Shop joker list.
- Available-joker bitset to prevent duplicates in shop/owned state.
- Joker sell value.
- Joker shake/score animation.
- Joker text feedback for chips, mult, XMult, money, and custom messages.
- Joker expiration animation/list.
- Copy behavior for Blueprint and Brainstorm.
- Null-card-safe joker scoring for non-card events.
- Special ownership hooks for Pareidolia, Shortcut, and Four Fingers.

Not implemented for jokers:

- Most of the full Balatro joker roster.
- Legendary joker acquisition; the rarity constant exists, but chance is 0.
- Joker editions/effects: Foil, Holographic, Polychrome, Negative.
- Negative joker capacity increase.
- Joker tooltips/descriptions.
- Discover/collection UI.
- Destruction and shop-interaction event hooks for future jokers.
- Joker behavior that depends on unimplemented systems such as tarot, spectral cards, packs, vouchers, modifier scoring, planet-card UI, or deck manipulation.

## Implemented Shop and Economy Details

Implemented:

- Starting money: $4.
- Blind rewards:
  - Small Blind: $3.
  - Big Blind: $4.
  - Boss Blind: $5.
  - Showdown Blind: $8.
- Remaining-hand reward during cashout.
- Interest: $1 per $5, capped at $5.
- Joker purchase prices from base values.
- First-pass voucher purchase prices from base values.
- Clearance Sale reduces shop item prices by 25%.
- Joker sell prices at half purchase value.
- Reroll base cost $5, increasing by $1 per reroll during the shop visit.
- Reroll Surplus lowers reroll costs by $2.
- Grabber adds one hand per round.
- Wasteful adds one discard per round.
- Seed Money raises the interest cap to $10.
- Reroll removes current shop items, returns unbought jokers to availability, and creates new shop items.

Not implemented:

- Pack families beyond Buffoon, Celestial, Arcana, and Standard Packs.
- Consumable inventory.
- Voucher upgrades and voucher families beyond the first-pass set.
- Non-joker/non-pack/non-voucher shop item families.
- Economy modifiers from deck backs.
- Credit Card-style debt behavior.

Partially implemented (Tags first slice):

- Each ante's blind-select screen pre-rolls a Tag for both Small and Big Blind and previews them as 8x8 sprites next to each blind. Skipping awards the previewed Tag for that blind.
- Tag pool is Investment, Handy, Garbage, Coupon (all min ante 1).
- Investment Tag pays a flat $25 immediately on skip.
- Handy Tag pays $1 per `max_hands` immediately on skip (first-pass formula; full Balatro uses cumulative hands played, which is not yet tracked).
- Garbage Tag pays $1 per `max_discards` immediately on skip (same first-pass deviation).
- Coupon Tag is queued at skip and applied once when the next shop creates its items: every generated joker and pack shop item is set to $0. Reroll does not re-apply the discount.
- Blind-select view shows the rolled tag's 8x8 sprite from `graphics/tags.png` plus a text banner naming it. The PNG is processed once by `scripts/quantize_tags.py` into a 192x8 8-bit indexed image with a 256-entry palette laid out as 16 sub-palettes of 16 colors each; tag i uses sub-palette (i mod 16). Tag art is loaded into the reserved OBJ palette bank (`TAG_PB`) and a fixed OBJ tile slot at draw time.
- Buffoon Tag is intentionally deferred until the shop pack area can host an extra free pack slot. Double, Negative, Orbital, and other higher-complexity tags are out of scope for this slice.

## Implemented UI, Graphics, and Audio

Implemented graphics/UI:

- Splash/disclaimer screen.
- Main menu background.
- Animated ace card on main menu.
- Game background.
- Card-playing background.
- Round-end background/panel.
- Shop background/panel.
- Pack-open background with visible skip button.
- Blind-select background/panel.
- Affine background layer and HBlank handling.
- Card sprites.
- First-pass recolor visuals for Bonus, Mult, Wild, Glass, Steel, and Gold playing-card enhancements.
- Joker sprites.
- Blind token sprites.
- Text rendering using the custom system font.
- Button highlights.
- Selection grids for card, joker, shop, and bottom-button rows.
- Panel slide/pop animations.
- Shop light palette animation.
- Joker/card shake animation hooks.
- Score flame animation.

Implemented audio:

- Main theme playback.
- Button sound.
- Card focus/select/deselect/draw/discard-style sounds.
- Chips card sound.
- Generic chips sound.
- Mult sound.
- XMult sound.
- Chips accumulation sound.
- Pop sound.

Not implemented or TODO:

- Dedicated money sound effect.
- Some reward-counting sound effects.
- Options menu for audio, speed, controls, or accessibility.

## Implemented Technical/Engine Support

Implemented:

- State table for splash, menu, playing, round-end, shop, pack-open, blind-select, lose, and win states.
- Sprite abstraction.
- Selection grid abstraction.
- Button abstraction.
- List, pool allocator, and bitset utilities.
- Protected unsigned integer add/multiply helpers.
- Text truncation/suffixing for large values.
- Build system and Docker build setup.
- Doxygen configuration.
- Unit tests for lower-level utility modules plus pure blind, hand-level, and card-modifier helpers.

Partially implemented/refactor-in-progress:

- `GameVariables` is defined but empty and explicitly marked WIP.
- `common_ui` exists as a compatibility layer and currently delegates to legacy background switching.
- Some gameplay variables remain file-static in `source/game.c`.

## Not Implemented Compared to Full Balatro

Major gameplay systems absent:

- Deck/back selection and deck-specific rules.
- Full set of Balatro decks.
- Full joker roster.
- Joker stickers.
- Joker editions and negative joker capacity effects.
- Full playing card enhancement roster and behavior.
- Playing card seal scoring/rendering.
- Playing card edition scoring/rendering.
- Full Tarot roster and delayed-use Tarot inventory. Arcana Packs currently support only immediate-use Empress, Hierophant, Lovers, Chariot, and Devil enhancement effects.
- Planet card inventory and delayed-use UI; current Celestial Pack choices are card sprites that apply immediately.
- Spectral cards.
- Full voucher roster and upgrade voucher chains.
- Pack families beyond Buffoon, Celestial, Arcana, and Standard Packs.
- Tags from skipped blinds.
- Most boss blind effects.
- Run seed entry/display.
- Challenge runs.
- Stake difficulties.
- Unlocks.
- Collection.
- Statistics.
- Achievements.
- Profiles.
- Settings.
- Pause menu.
- Deck-view/peek UI.
- Consumable slots.
- Card removal and full deck-editing flows beyond first-pass Standard Pack card additions.
- Shop item types beyond jokers.
- Boss reroll vouchers or mechanics.
- Endless mode past Ante 8.
- Final score/run summary.
- Save/load persistence.

Card system gaps:

- The deck is initialized as a plain 52-card deck outside of debug paths, but first-pass Standard Packs can add duplicate cards to the discard pile during a run.
- Card enhancement acquisition is exposed only through the first-pass immediate-use Arcana Pack Tarots.
- There is no card edition scoring/rendering state in gameplay.
- There is no card seal scoring/rendering state in gameplay.
- There is no card destruction/removal system exposed through gameplay.
- There is no card removal, suit/rank conversion, or full deck editing system exposed through gameplay. Standard Pack additions intentionally allow duplicate cards for now.

Blind system gaps:

- Blind types are visually/data-defined, but most unique restrictions and side effects are still missing.
- Skipping blinds awards a first-pass Tag (Investment/Handy/Garbage/Coupon); the broader Tag roster, weighted rolling, and Tag sprite UI are not implemented.
- Showdown blinds exist in data/graphics flow, but their special effects are missing.

Shop gaps:

- Shop inventory is fixed to two joker offer slots plus two pack slots in one pack area.
- Shop can generate jokers, one first-pass voucher, Buffoon Packs, Celestial Packs, Arcana Packs, and Standard Packs; spectral items, direct consumable sales, and standalone playing-card shop items are pending.
- Non-joker/non-pack/non-voucher item generation/pools are not implemented yet.
- No full item descriptions or inspection UI beyond current joker and minimal pack summaries.

Menu/meta gaps:

- Only the play path is implemented on the main menu.
- No options/settings screen.
- No controls-remapping screen.
- No credits screen in-game.
- No seed screen.
- No run history.

## Known Caveats and Risks

- The project README describes the ROM as a minimal tech demo, and the source reflects that scope.
- Boss blind score multipliers/rewards are implemented, but boss blind effects are not.
- `PEEK_DECK` is implemented only as a first-pass active-round Deck View; `PAUSE_GAME` is still declared but not implemented as a real pause menu.
- `GameVariables` is currently an empty WIP refactor target, so many game systems still depend on file-static globals.
- Joker editions are represented by constants and a price lookup, but `joker_new()` always creates base-edition jokers.
- `MAX_SHOP_JOKERS` is fixed at 2 and the pack area is fixed at two pack slots; both are explicitly marked as needing future dynamic item support.
- Interest uses run modifiers for first-pass voucher support; other interest-related joker/deck-back behavior is still pending.
- Some declared joker events are not dispatched in current gameplay flow, limiting future joker behavior until those hooks are connected.
- Non-card joker events are null-card safe, but many events still dispatch immediately without a dedicated animation substate.

## Test Coverage Status

Implemented tests:

- Pool allocator tests.
- List tests, including insertion, removal, iteration, and swap.
- Bitset tests.
- Utility formatting tests for suffixed integer strings.
- Pure blind helper tests.
- Hand-level helper tests.
- Card-modifier helper tests.
- Pack helper tests.

Not covered by automated tests:

- Game state transitions.
- Round flow.
- Scoring pipeline.
- Hand analysis edge cases beyond incidental use.
- Joker effects.
- Shop behavior.
- Blind selection and progression.
- Sprite/UI behavior.
- Audio behavior.
- Win/loss/restart flow.
