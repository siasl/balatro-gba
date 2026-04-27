# Tarot Cards Spec

## Goal

Add Tarot cards as consumable effects that mutate playing cards, money, jokers, or card state. Tarot should be implemented after playing-card modifiers and a basic consumable/pack flow exist.

## Dependencies

Recommended prerequisites:

- [Playing Card Modifiers](playing-card-modifiers.md)
- [Booster Packs](booster-packs.md)
- [Generic Shop Items](generic-shop-items.md)

## Current State

There is no consumable model, consumable slots, card-targeting UI, or tarot registry.

## Requirements

### Functional

- Define tarot card registry.
- Support tarot effects that target selected cards.
- Support tarot effects that do not require card selection.
- Add consumable inventory slots or immediate-use pack behavior.
- Add card-targeting UI for tarot use.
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
    u32 (*effect)(TarotType type, CardObject** targets, int target_count);
} TarotInfo;
```

## Targeting UI

Add a generic card target selection mode:

- Enter from pack option or consumable inventory.
- Reuse hand/card selection code where possible.
- Show selectable cards in hand or pack-generated card row.
- Enforce target count.
- Confirm with A or cancel with B.

For tarot that modifies cards in hand, target `CardObject`s in current hand.

## Initial Tarot Set

Start with simpler effects:

- The Empress: selected cards become Mult Cards.
- The Hierophant: selected cards become Bonus Cards.
- The Lovers: selected card becomes Wild.
- The Chariot: selected card becomes Steel.
- Justice: selected card becomes Glass.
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

- Target count validation.
- Enhancement tarot sets correct card enhancement.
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
2. Add tarot registry.
3. Add generic card-targeting mode.
4. Implement simple enhancement/suit tarots.
5. Implement destroy/rank/copy tarots.
6. Add inventory behavior.
7. Add remaining generation/economy tarots.

