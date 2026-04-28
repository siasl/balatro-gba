# Planet Cards and Hand Levels Spec

## Goal

Add hand levels and Planet cards so poker hands can be upgraded over a run. This unlocks Celestial Packs and many Balatro scoring decisions while keeping the first implementation relatively contained.

## Current State

Relevant files:

- `include/game.h`
- `source/game.c`
- `source/hand_analysis.c`
- `include/hand_levels.h`
- `source/hand_levels.c`
- `include/pack.h`
- `source/pack.c`

Hand values are level-aware through `source/hand_levels.c`, and new runs reset hand levels to level 1. Planet-to-hand mapping, display-name lookup, upgrade helpers, and pure tests are implemented.

Celestial Packs now provide the smallest playable real Planet acquisition path: the shop's separate pack area can offer a Celestial Pack, the pack-open state shows distinct Planet card sprite options, and picking a Planet immediately upgrades its matching hand level. This is not a consumable inventory yet; Planets are acquired and used in the same action.

## Requirements

### Functional

- Track level for each `enum HandType`.
- Track current chips/mult for each hand type.
- Upgrade a hand type when a planet card is used.
- Display upgraded chips/mult during hand selection/scoring.
- Preserve current base values at run start.
- Reset hand levels on new run.

### Non-Functional

- Keep hand value lookup O(1).
- Avoid dynamic allocation for hand-level data.
- Make hand upgrade logic independent from the eventual pack/shop UI.

## Proposed Data Model

Replace or extend `HandValues`:

```c
typedef struct
{
    u32 base_chips;
    u32 base_mult;
    u32 chips_per_level;
    u32 mult_per_level;
    char* display_name;
} HandLevelInfo;

typedef struct
{
    u8 level;
    u32 chips;
    u32 mult;
} HandRunState;
```

In `source/game.c`:

```c
static HandRunState hand_run_state[GAME_HAND_TYPE_COUNT];
```

Add `GAME_HAND_TYPE_COUNT` or use `FLUSH_FIVE + 1`.

Planet mapping:

```c
typedef enum PlanetType
{
    PLANET_PLUTO,    // High Card
    PLANET_MERCURY,  // Pair
    PLANET_URANUS,   // Two Pair
    PLANET_VENUS,    // Three of a Kind
    PLANET_SATURN,   // Straight
    PLANET_JUPITER,  // Flush
    PLANET_EARTH,    // Full House
    PLANET_MARS,     // Four of a Kind
    PLANET_NEPTUNE,  // Straight Flush
    PLANET_PLANET_X, // Five of a Kind
    PLANET_CERES,    // Flush House
    PLANET_ERIS,     // Flush Five
    PLANET_MAX
} PlanetType;
```

Royal Flush should use Straight Flush values/upgrades unless the project deliberately diverges.

## New API

```c
void hand_levels_init_run(void);
void hand_level_upgrade(enum HandType hand_type);
const HandRunState* hand_level_get(enum HandType hand_type);
enum HandType planet_get_hand_type(enum PlanetType planet);
```

Longer-term, move this to `source/hand_levels.c` / `include/hand_levels.h`.

## Integration Points

### Hand Selection

`set_hand()` should fetch current values from `hand_run_state[hand_type]` instead of `hand_base_values[hand_type]`.

### Round Display

When a hand is selected:

- Show hand name.
- Use upgraded chips/mult.
- Optional later: show level.

### Planet Use

Implemented paths:

- Debug/test helper during hand selection can still apply the current hand's matching Planet upgrade.
- Celestial Pack options call the Planet upgrade helper immediately when selected.

The current gameplay path is equivalent to:

```c
void use_planet(enum PlanetType planet)
{
    hand_level_upgrade(planet_get_hand_type(planet));
}
```

There is still no held Planet card object, consumable slot, or delayed-use inventory.

## UI Requirements

Minimum:

- Planet card name.
- Target hand type.
- Current level or resulting level.

Current implemented slice:

- Celestial Pack options are rendered as Planet card sprites with selected Planet/hand text.
- The chosen option uses the normal focused-card raise.
- Picking a Planet immediately applies the level upgrade.

Later:

- Consumable inventory and delayed use.
- Animated "Level Up" message.
- Updated chips/mult preview.

## Tests

Pure tests:

- Run initialization sets all levels to 1 and values to base table.
- Upgrading Pair increments Pair level and values only.
- Planet-to-hand mapping is correct.
- Royal Flush resolves to Straight Flush hand values or documented chosen behavior.

Manual tests:

- Upgrade a hand, then play it and verify displayed chips/mult.
- Buy a Celestial Pack, confirm it offers distinct Planet card sprite choices, pick one, and verify the matching hand level/chips/mult update immediately.
- Start new run and verify levels reset.

## Milestones

1. Extract hand value table into level-aware data.
2. Add run-state hand levels.
3. Update `set_hand()` to use current hand state.
4. Add planet enum and upgrade helper.
5. Add tests for upgrade math.
6. Expose through Celestial Pack/shop flow after pack infrastructure exists. Complete for Planet card sprite options with immediate Planet upgrades.
7. Add consumable inventory and delayed Planet use later.
