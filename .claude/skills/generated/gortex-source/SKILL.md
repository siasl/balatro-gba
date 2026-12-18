---
name: gortex-source
description: "Work in the source area — 6 symbols across 2 files (83% cohesion)"
---

# source

6 symbols | 2 files | 83% cohesion

## When to Use

Use this skill when working on files in:
- `source/game.c`
- `source/joker_effects.c`

## Key Files

| File | Symbols |
|------|---------|
| `source/game.c` | get_scored_card_index |
| `source/joker_effects.c` | seltzer_joker_effect, hack_joker_effect, photograph_joker_effect, dusk_joker_effect, sock_and_buskin_joker_effect |

## Connected Communities

- **source** (2 cross-edges)
- **source** (1 cross-edges)

## How to Explore

```
get_communities with id: "community-125"
smart_context with task: "understand source", format: "gcx"
```

_`format: "gcx"` returns the [GCX1 compact wire format](../../docs/wire-format.md) — round-trippable, ~27% fewer tokens than JSON. Drop it for JSON output; agents using `@gortex/wire` or the Go `github.com/gortexhq/gcx-go` package decode either._
