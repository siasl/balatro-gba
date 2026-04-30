#ifndef TAG_H
#define TAG_H

#ifdef TAG_HOST_TEST
#include <stdbool.h>
#include <stdint.h>

typedef int16_t s16;
typedef int32_t s32;
typedef uint16_t u16;
typedef uint32_t u32;
#else
#include <tonc.h>
#endif

// First-pass Tag system. The roll pool, application timing, and money formulas
// here are intentionally simple; see docs and FEATURE_STATUS.md for deviations
// from full Balatro Tag semantics.
typedef enum TagType
{
    TAG_INVESTMENT,
    TAG_HANDY,
    TAG_GARBAGE,
    TAG_COUPON,
    TAG_MAX
} TagType;

typedef enum TagApplyTiming
{
    // Award fully realized at skip time (e.g. money tags).
    TAG_APPLY_ON_SKIP,
    // Pending at skip; drained when the next shop creates its items.
    TAG_APPLY_NEXT_SHOP_START,
} TagApplyTiming;

typedef struct TagInfo
{
    TagType type;
    const char* name;
    const char* short_text;
    TagApplyTiming timing;
    int min_ante;
    // Index in graphics/tags.png (0..23, matches the wiki's tag list ordering).
    // Each tag glyph is 8x8 = 1 tile in the generated 4bpp tagsTiles[].
    // The 16-color OBJ sub-palette for tag i lives at tagsPal[(i % 16) * 16].
    int gfx_index;
} TagInfo;

const TagInfo* tag_get_info(TagType type);

// Two palette banks reserved for tag sprite art (one per simultaneously
// displayed tag preview). Carved out of the joker pool; see include/joker.h
// JOKER_LAST_PB.
#define TAG_PB_SMALL 15
#define TAG_PB_BIG   14
// Each tag sprite is 8x8 = 1 4bpp tile.
#define TAG_SPRITE_TILES 1
// Number of 16-color sub-palettes packed into tagsPal[256].
#define TAG_PALETTE_BANKS 16

// Pure money helpers (host-testable).
int tag_investment_money(void);
int tag_handy_money(int max_hands_value);
int tag_garbage_money(int max_discards_value);

// Picks uniformly from tags whose min_ante <= current_ante. Returns TAG_MAX
// if no tag is eligible (should not happen for any current ante >= 1).
TagType tag_roll(int current_ante);

#define MAX_PENDING_TAGS 8

typedef struct PendingTags
{
    TagType items[MAX_PENDING_TAGS];
    int count;
} PendingTags;

void pending_tags_clear(PendingTags* pending);
bool pending_tags_push(PendingTags* pending, TagType type);
int pending_tags_count(const PendingTags* pending);

typedef void (*PendingTagApplyFn)(TagType type, void* ctx);

// Removes (and applies) every pending tag whose timing matches `timing`,
// preserving the relative order of the remaining tags. Tags are applied in
// FIFO order.
void pending_tags_drain_for_timing(
    PendingTags* pending,
    TagApplyTiming timing,
    PendingTagApplyFn apply,
    void* ctx
);

#endif // TAG_H
