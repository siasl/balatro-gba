#include "pack.h"

#include "bitset.h"

#include <stddef.h>

// Static pack info table. Prices/counts mirror Balatro's Buffoon Pack values
// (Normal $4 / 2-pick-1, Jumbo $6 / 4-pick-1, Mega $8 / 4-pick-2). Only Buffoon
// is implemented in this pass; other pack rows are intentionally absent.
static const PackInfo s_pack_infos[] = {
    {PACK_BUFFOON, PACK_SIZE_NORMAL, 2, 1, 4},
    {PACK_BUFFOON, PACK_SIZE_JUMBO,  4, 1, 6},
    {PACK_BUFFOON, PACK_SIZE_MEGA,   4, 2, 8},
};

#define PACK_INFOS_COUNT ((int)(sizeof(s_pack_infos) / sizeof(s_pack_infos[0])))

const PackInfo* pack_get_info(PackType type, PackSize size)
{
    for (int i = 0; i < PACK_INFOS_COUNT; i++)
    {
        if (s_pack_infos[i].type == type && s_pack_infos[i].size == size)
        {
            return &s_pack_infos[i];
        }
    }
    return NULL;
}

const char* pack_get_display_name(PackType type, PackSize size)
{
    if (type == PACK_BUFFOON)
    {
        switch (size)
        {
            case PACK_SIZE_NORMAL: return "Buffoon Pack";
            case PACK_SIZE_JUMBO:  return "Jumbo Buffoon";
            case PACK_SIZE_MEGA:   return "Mega Buffoon";
            default: break;
        }
    }
    return "Pack";
}

int pack_pick_distinct_joker_ids(
    Bitset* available,
    int max_id,
    int count,
    int* out_ids,
    PackRngFunc rng
)
{
    if (available == NULL || out_ids == NULL || rng == NULL || count <= 0 || max_id <= 0)
    {
        return 0;
    }

    // Collect all available IDs into a working list, then sample without
    // replacement. This is a pure helper so it does not mutate `available`.
    int picked = 0;
    // Fixed cap matches MAX_DEFINABLE_JOKERS practical bound.
    int avail_ids[256];
    int avail_count = 0;
    for (int id = 0; id < max_id && avail_count < (int)(sizeof(avail_ids) / sizeof(avail_ids[0]));
         id++)
    {
        if (bitset_get_idx(available, id))
        {
            avail_ids[avail_count++] = id;
        }
    }

    while (picked < count && avail_count > 0)
    {
        int idx = rng() % avail_count;
        out_ids[picked++] = avail_ids[idx];
        // Swap-remove
        avail_ids[idx] = avail_ids[avail_count - 1];
        avail_count--;
    }

    return picked;
}
