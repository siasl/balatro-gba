---
name: gortex-pack
description: "Work in the pack area — 11 symbols across 1 files (53% cohesion)"
---

# pack

11 symbols | 1 files | 53% cohesion

## When to Use

Use this skill when working on files in:
- `tests/pack/pack_test.c`

## Key Files

| File | Symbols |
|------|---------|
| `tests/pack/pack_test.c` | main, test_standard_display_names, test_unimplemented_pack_returns_null, test_buffoon_normal_info, test_arcana_display_names, ... |

## Entry Points

- `tests/pack/pack_test.c::main`

## Connected Communities

- **include** (4 cross-edges)
- **pack** (3 cross-edges)
- **source** (3 cross-edges)
- **include** (2 cross-edges)
- **source** (2 cross-edges)
- **source** (2 cross-edges)
- **source** (1 cross-edges)
- **source** (1 cross-edges)

## How to Explore

```
get_communities with id: "community-14"
smart_context with task: "understand pack", format: "gcx"
find_usages with id: "tests/pack/pack_test.c::main", format: "gcx"
```

_`format: "gcx"` returns the [GCX1 compact wire format](../../docs/wire-format.md) — round-trippable, ~27% fewer tokens than JSON. Drop it for JSON output; agents using `@gortex/wire` or the Go `github.com/gortexhq/gcx-go` package decode either._
