#include "tag.h"

#include <stdlib.h>

#ifdef TAG_HOST_TEST
#define TAG_RAND() rand()
#else
#include <tonc.h>
#define TAG_RAND() ((int)random())
#endif

#define INVESTMENT_PAYOUT 25

// gfx_index values match the order at https://balatrowiki.org/w/Tags
// (Uncommon=0, Rare=1, Negative=2, Foil=3, Holographic=4, Polychrome=5,
//  Investment=6, Voucher=7, Boss=8, Standard=9, Charm=10, Meteor=11,
//  Buffoon=12, Handy=13, Garbage=14, Ethereal=15, Coupon=16, ...).
static const TagInfo TAG_REGISTRY[TAG_MAX] = {
    [TAG_INVESTMENT] = {TAG_INVESTMENT, "Investment", "+$25",             TAG_APPLY_ON_SKIP,         1, 6 },
    [TAG_HANDY] = {TAG_HANDY,      "Handy",      "+$1/hand played",  TAG_APPLY_ON_SKIP,         1, 13},
    [TAG_GARBAGE] = {TAG_GARBAGE,    "Garbage",    "+$1/ unused disc", TAG_APPLY_ON_SKIP,         1, 14},
    [TAG_COUPON] = {TAG_COUPON,     "Coupon",     "next shop free",   TAG_APPLY_NEXT_SHOP_START, 1, 16},
};

const TagInfo* tag_get_info(TagType type)
{
    if ((int)type < 0 || (int)type >= TAG_MAX)
    {
        return NULL;
    }
    return &TAG_REGISTRY[type];
}

int tag_investment_money(void)
{
    return INVESTMENT_PAYOUT;
}

int tag_handy_money(int max_hands_value)
{
    return max_hands_value < 0 ? 0 : max_hands_value;
}

int tag_garbage_money(int max_discards_value)
{
    return max_discards_value < 0 ? 0 : max_discards_value;
}

TagType tag_roll(int current_ante)
{
    TagType eligible[TAG_MAX];
    int count = 0;
    for (int i = 0; i < TAG_MAX; i++)
    {
        if (TAG_REGISTRY[i].min_ante <= current_ante)
        {
            eligible[count++] = (TagType)i;
        }
    }
    if (count == 0)
    {
        return TAG_MAX;
    }
    return eligible[TAG_RAND() % count];
}

void pending_tags_clear(PendingTags* pending)
{
    if (pending == NULL)
    {
        return;
    }
    pending->count = 0;
}

bool pending_tags_push(PendingTags* pending, TagType type)
{
    if (pending == NULL || pending->count >= MAX_PENDING_TAGS)
    {
        return false;
    }
    if ((int)type < 0 || (int)type >= TAG_MAX)
    {
        return false;
    }
    pending->items[pending->count++] = type;
    return true;
}

int pending_tags_count(const PendingTags* pending)
{
    return pending == NULL ? 0 : pending->count;
}

void pending_tags_drain_for_timing(
    PendingTags* pending,
    TagApplyTiming timing,
    PendingTagApplyFn apply,
    void* ctx
)
{
    if (pending == NULL || pending->count == 0)
    {
        return;
    }
    int kept = 0;
    for (int i = 0; i < pending->count; i++)
    {
        TagType t = pending->items[i];
        const TagInfo* info = tag_get_info(t);
        if (info != NULL && info->timing == timing)
        {
            if (apply != NULL)
            {
                apply(t, ctx);
            }
        }
        else
        {
            pending->items[kept++] = t;
        }
    }
    pending->count = kept;
}
