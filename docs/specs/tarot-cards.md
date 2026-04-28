# Tarot Cards Spec

## Goal

Add Tarot cards as consumable effects that mutate playing cards, money, jokers, or card state. Tarot should be implemented after playing-card modifiers and a basic consumable/pack flow exist.

## Dependencies

Recommended prerequisites:

- [Playing Card Modifiers](playing-card-modifiers.md)
- [Booster Packs](booster-packs.md)
- [Generic Shop Items](generic-shop-items.md)

## Current State

There is no consumable inventory or delayed-use consumable model. A first-pass Tarot registry now exists in `include/pack.h`/`source/pack.c`, and Arcana Packs can generate immediate-use Tarot options through `GAME_STATE_PACK_OPEN`.

Implemented immediate-use Arcana Tarots:

- The Empress: selected target cards become Mult Cards.
- The Hierophant: selected target cards become Bonus Cards.
- The Lovers: selected target card becomes Wild.
- The Chariot: selected target card becomes Steel.
- The Devil: selected target card becomes Gold.

Justice is present in data but disabled until Glass Card scoring and break behavior are cleanly implemented.

## Requirements

### Functional

- Define tarot card registry.
- Support tarot effects that target selected cards.
- Support tarot effects that do not require card selection.
- Add consumable inventory slots or immediate-use pack behavior. Immediate-use pack behavior is implemented for the first Arcana slice.
- Add card-targeting UI for tarot use. A pack-open targeting substate exists for temporary card views backed by run `Card` pointers.
- Apply card mutations persistently to the current deck.

### Non-Functional

- Tarot effects should be table-driven where possible.
- Target validation should be reusable by spectral cards.
- Effects should fail cleanly if no valid target exists.

## Proposed Data Model

```c
typedef enum ConsumableType
{
    CONSUMABLE_TAROT,
    CONSUMABLE_PLANET,
    CONSUMABLE_SPECTRAL,
} ConsumableType;

typedef enum TarotType
{
    TAROT_FOOL,
    TAROT_MAGICIAN,
    TAROT_HIGH_PRIESTESS,
    TAROT_EMPRESS,
    TAROT_EMPEROR,
    TAROT_HIEROPHANT,
    TAROT_LOVERS,
    TAROT_CHARIOT,
    TAROT_JUSTICE,
    TAROT_HERMIT,
    TAROT_WHEEL_OF_FORTUNE,
    TAROT_STRENGTH,
    TAROT_HANGED_MAN,
    TAROT_DEATH,
    TAROT_TEMPERANCE,
    TAROT_DEVIL,
    TAROT_TOWER,
    TAROT_STAR,
    TAROT_MOON,
    TAROT_SUN,
    TAROT_JUDGEMENT,
    TAROT_WORLD,
    TAROT_MAX
} TarotType;

typedef struct TarotInfo
{
    u8 price;
    u8 min_targets;
    u8 max_targets;
    bool can_use_in_pack;
    bool can_use_from_inventory;
    CardEnhancement target_enhancement;
    bool enabled;
    bool can_use_in_pack;
} TarotInfo;
```

## Targeting UI

A reusable card target selection mode is started inside `GAME_STATE_PACK_OPEN`:

- Enter from pack option or consumable inventory.
- Reuse hand/card selection code where possible.
- Show selectable cards in hand or pack-generated card row. Current implementation builds a temporary target row from deck, discard, and hand cards.
- Enforce target count.
- Confirm or cancel cleanly.

For immediate-use Arcana Tarots, target temporary `CardObject`s that wrap persistent run `Card` pointers; destroy only the temporary wrappers after apply/cancel.

## Initial Tarot Set

Start with simpler effects:

- The Empress: selected cards become Mult Cards.
- The Hierophant: selected cards become Bonus Cards.
- The Lovers: selected card becomes Wild.
- The Chariot: selected card becomes Steel.
- Justice: selected card becomes Glass. Defined but disabled until Glass break behavior is implemented.
- The Devil: selected card becomes Gold.
- The Star/Moon/Sun/World: convert selected cards to a suit.
- Strength: increase rank of selected cards.
- Hanged Man: destroy selected cards.

Later:

- Fool: repeats last tarot/planet.
- Emperor/High Priestess: generate consumables.
- Wheel of Fortune: random joker edition.
- Judgement: create joker.
- Death: copy one selected card into another.
- Hermit/Temperance: economy effects.

## Integration Points

- Arcana Pack generates tarot options.
- Generic shop can sell tarot directly if consumable slots exist.
- Consumable inventory UI allows using/storing tarot.
- Tarot effects mutate `Card` objects, not just `CardObject` sprites.

## Tests

Pure tests:

- Target count validation. Implemented for first-pass Tarot metadata.
- Enhancement tarot sets correct card enhancement. Currently covered through card enhancement helper tests and pack metadata tests; gameplay application still needs emulator/manual validation.
- Suit tarot sets correct suit.
- Destroy tarot removes card from run deck/hand correctly.
- Strength wraps or caps ranks according to chosen rules.

Manual tests:

- Open Arcana Pack.
- Choose tarot.
- Select valid targets.
- Confirm mutation persists after discard/draw.

## Milestones

1. Add consumable and tarot enums.
2. Add tarot registry. Complete for first-pass immediate-use Tarots in pack data.
3. Add generic card-targeting mode. Started for Arcana Pack temporary target-card rows.
4. Implement simple enhancement/suit tarots. Enhancement Tarots complete for Empress, Hierophant, Lovers, Chariot, and Devil.
5. Implement destroy/rank/copy tarots.
6. Add inventory behavior.
7. Add remaining generation/economy tarots.
