#include "deck_gfx.h"
#include "sprite.h"
#include "tonc.h"

#include <stddef.h>
#include <stdlib.h>

u16 pal_obj_mem[256];
u32 tile_mem[1][16384];

const unsigned short deck_gfxPal[1] = {0};
const unsigned int deck_gfxTiles[1] = {0};

Sprite* sprite_new(GBAL_UNUSED u16 a0, GBAL_UNUSED u16 a1, GBAL_UNUSED u32 tid, GBAL_UNUSED u32 pb, GBAL_UNUSED int sprite_index)
{
    return calloc(1, sizeof(Sprite));
}

void sprite_destroy(Sprite** sprite)
{
    if (sprite == NULL || *sprite == NULL)
        return;

    free(*sprite);
    *sprite = NULL;
}

SpriteObject* sprite_object_new(void)
{
    return calloc(1, sizeof(SpriteObject));
}

void sprite_object_destroy(SpriteObject** sprite_object)
{
    if (sprite_object == NULL || *sprite_object == NULL)
        return;

    sprite_destroy(&((*sprite_object)->sprite));
    free(*sprite_object);
    *sprite_object = NULL;
}

void sprite_object_update(GBAL_UNUSED SpriteObject* sprite_object)
{
}

void sprite_object_set_sprite(SpriteObject* sprite_object, Sprite* sprite)
{
    if (sprite_object == NULL)
        return;

    sprite_object->sprite = sprite;
}

void sprite_object_shake(GBAL_UNUSED SpriteObject* sprite_object, GBAL_UNUSED mm_word sound_id)
{
}

Sprite* sprite_object_get_sprite(SpriteObject* sprite_object)
{
    if (sprite_object == NULL)
        return NULL;

    return sprite_object->sprite;
}
