---
name: gortex-include
description: "Work in the include area — 6 symbols across 2 files (52% cohesion)"
---

# include

6 symbols | 2 files | 52% cohesion

## When to Use

Use this skill when working on files in:
- `include/card.h`
- `tests/card/card_test.c`

## Key Files

| File | Symbols |
|------|---------|
| `include/card.h` | card_has_scored_modifier_effect, card_get_scored_modifier_effect |
| `tests/card/card_test.c` | test_mult_card_scored_effect, test_bonus_card_scored_effect, main, test_card_new_defaults_to_no_modifiers |

## Entry Points

- `tests/card/card_test.c::main`

## Connected Communities

- **include** (5 cross-edges)
- **include** (3 cross-edges)
- **blind** (1 cross-edges)

## How to Explore

```
get_communities with id: "community-25"
smart_context with task: "understand include", format: "gcx"
find_usages with id: "tests/card/card_test.c::main", format: "gcx"
```

_`format: "gcx"` returns the [GCX1 compact wire format](../../docs/wire-format.md) — round-trippable, ~27% fewer tokens than JSON. Drop it for JSON output; agents using `@gortex/wire` or the Go `github.com/gortexhq/gcx-go` package decode either._
