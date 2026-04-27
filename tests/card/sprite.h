#ifndef SPRITE_H
#define SPRITE_H

#include "maxmod.h"
#include "tonc.h"

#define CARD_SPRITE_SIZE 32

typedef struct
{
    OBJ_ATTR* obj;
    POINT pos;
    int idx;
} Sprite;

typedef struct
{
    Sprite* sprite;
    FIXED tx, ty;
    FIXED x, y;
    FIXED vx, vy;
    FIXED tscale;
    FIXED scale;
    FIXED vscale;
    FIXED trotation;
    FIXED rotation;
    FIXED vrotation;
    bool focused;
} SpriteObject;

Sprite* sprite_new(u16 a0, u16 a1, u32 tid, u32 pb, int sprite_index);
void sprite_destroy(Sprite** sprite);
SpriteObject* sprite_object_new(void);
void sprite_object_destroy(SpriteObject** sprite_object);
void sprite_object_update(SpriteObject* sprite_object);
void sprite_object_set_sprite(SpriteObject* sprite_object, Sprite* sprite);
void sprite_object_shake(SpriteObject* sprite_object, mm_word sound_id);
Sprite* sprite_object_get_sprite(SpriteObject* sprite_object);

static inline void sprite_position(Sprite* sprite, int x, int y)
{
    if (sprite == NULL)
        return;

    sprite->pos.x = x;
    sprite->pos.y = y;
}

#endif
