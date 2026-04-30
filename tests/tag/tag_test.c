#include "tag.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int s_apply_count = 0;
static TagType s_apply_log[MAX_PENDING_TAGS];

static void test_apply(TagType type, void* ctx)
{
    (void)ctx;
    s_apply_log[s_apply_count++] = type;
}

static void test_registry(void)
{
    for (int i = 0; i < TAG_MAX; i++)
    {
        const TagInfo* info = tag_get_info((TagType)i);
        assert(info != NULL);
        assert(info->type == (TagType)i);
        assert(info->name != NULL);
        assert(info->short_text != NULL);
        assert(info->min_ante >= 1);
    }
    assert(tag_get_info((TagType)-1) == NULL);
    assert(tag_get_info(TAG_MAX) == NULL);
}

static void test_money_helpers(void)
{
    assert(tag_investment_money() == 25);
    assert(tag_handy_money(4) == 4);
    assert(tag_handy_money(0) == 0);
    assert(tag_handy_money(-5) == 0);
    assert(tag_garbage_money(3) == 3);
    assert(tag_garbage_money(0) == 0);
    assert(tag_garbage_money(-1) == 0);
}

static void test_roll_respects_min_ante(void)
{
    srand(1);
    bool seen[TAG_MAX] = {false};
    for (int i = 0; i < 1000; i++)
    {
        TagType t = tag_roll(1);
        assert(t >= 0 && t < TAG_MAX);
        const TagInfo* info = tag_get_info(t);
        assert(info != NULL);
        assert(info->min_ante <= 1);
        seen[t] = true;
    }
    // All first-slice tags should be reachable at ante 1.
    for (int i = 0; i < TAG_MAX; i++)
    {
        assert(seen[i]);
    }
    // Ante 0 should yield TAG_MAX (nothing eligible) given current registry.
    assert(tag_roll(0) == TAG_MAX);
}

static void test_pending_queue(void)
{
    PendingTags pending;
    pending_tags_clear(&pending);
    assert(pending_tags_count(&pending) == 0);

    assert(pending_tags_push(&pending, TAG_INVESTMENT));
    assert(pending_tags_push(&pending, TAG_COUPON));
    assert(pending_tags_push(&pending, TAG_HANDY));
    assert(pending_tags_count(&pending) == 3);

    // Reject invalid type.
    assert(!pending_tags_push(&pending, TAG_MAX));

    // Drain only TAG_APPLY_NEXT_SHOP_START (Coupon).
    s_apply_count = 0;
    pending_tags_drain_for_timing(&pending, TAG_APPLY_NEXT_SHOP_START, test_apply, NULL);
    assert(s_apply_count == 1);
    assert(s_apply_log[0] == TAG_COUPON);
    assert(pending_tags_count(&pending) == 2);
    assert(pending.items[0] == TAG_INVESTMENT);
    assert(pending.items[1] == TAG_HANDY);

    // Drain on-skip ones.
    s_apply_count = 0;
    pending_tags_drain_for_timing(&pending, TAG_APPLY_ON_SKIP, test_apply, NULL);
    assert(s_apply_count == 2);
    assert(s_apply_log[0] == TAG_INVESTMENT);
    assert(s_apply_log[1] == TAG_HANDY);
    assert(pending_tags_count(&pending) == 0);

    // Fill to capacity then refuse extra.
    pending_tags_clear(&pending);
    for (int i = 0; i < MAX_PENDING_TAGS; i++)
    {
        assert(pending_tags_push(&pending, TAG_HANDY));
    }
    assert(!pending_tags_push(&pending, TAG_HANDY));
    assert(pending_tags_count(&pending) == MAX_PENDING_TAGS);
}

int main(void)
{
    test_registry();
    test_money_helpers();
    test_roll_respects_min_ante();
    test_pending_queue();
    printf("tag_test: OK\n");
    return 0;
}
