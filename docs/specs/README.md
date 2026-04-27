# Gameplay Feature Specs

These specs break the current "closer to full Balatro" roadmap into implementable feature tracks. They assume the current architecture described in `FEATURE_STATUS.md`: a playable run loop centered in `source/game.c`, card/hand logic in `source/card.c` and `source/hand_analysis.c`, blind data in `source/blind.c`, and joker behavior in `source/joker.c` and `source/joker_effects.c`.

Recommended implementation order:

1. [Joker Event Hooks](joker-event-hooks.md)
2. [Boss Blind Effects](boss-blind-effects.md)
3. [Planet Cards and Hand Levels](planet-cards-and-hand-levels.md)
4. [Booster Packs](booster-packs.md)
5. [Playing Card Modifiers](playing-card-modifiers.md)
6. [Tarot Cards](tarot-cards.md)
7. [Generic Shop Items](generic-shop-items.md)
8. [Vouchers](vouchers.md)
9. [Deck Selection and Stakes](deck-selection-and-stakes.md)
10. [Save, Meta, and Utility UI](save-meta-and-utility-ui.md)

Current roadmap note: the generic shop foundation and Buffoon Pack flow are now partially complete. The next pack slice is Celestial Packs / real Planet acquisition; later shop expansion can add vouchers, consumables, and additional item pools.

Each spec includes:

- Goal and scope.
- Current code touchpoints.
- Proposed data model changes.
- Gameplay/state-flow changes.
- UI/audio requirements.
- Test plan.
- Suggested milestones.

Shared implementation principles:

- Keep feature flags/data fields small and explicit; this is GBA code, and memory/layout matter.
- Prefer table-driven data for Balatro content where possible.
- Add the smallest generic abstraction that unlocks multiple content types.
- Avoid mixing large refactors with content additions unless the refactor is the feature.
- Add unit tests for pure logic, and keep hardware/UI behavior isolated behind narrow helpers where practical.
