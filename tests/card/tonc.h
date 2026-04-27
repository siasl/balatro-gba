#ifndef TEST_TONC_H
#define TEST_TONC_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define GBAL_UNUSED __attribute__((unused))

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t FIXED;

typedef struct
{
    int x;
    int y;
} POINT;

typedef struct
{
    int dummy;
} OBJ_ATTR;

typedef struct
{
    int dummy;
} OBJ_AFFINE;

#define FIX_ONE                     256
#define ATTR0_SQUARE                0
#define ATTR0_4BPP                  0
#define ATTR0_AFF                   0
#define ATTR1_SIZE_32               0
#define TILE_MEM_OBJ_CHARBLOCK0_IDX 0
#define TILE_SIZE                   1
#define CLR_MAG                     0
#define CLR_RED                     1

extern u16 pal_obj_mem[256];
extern u32 tile_mem[1][16384];

static inline FIXED int2fx(int value)
{
    return value * FIX_ONE;
}

static inline int fx2int(FIXED value)
{
    return value / FIX_ONE;
}

static inline void memcpy32(void* dst, const void* src, unsigned int count)
{
    memcpy(dst, src, count * sizeof(u32));
}

static inline void obj_hide(GBAL_UNUSED OBJ_ATTR* obj)
{
}

static inline void obj_unhide(GBAL_UNUSED OBJ_ATTR* obj, GBAL_UNUSED int mode)
{
}

#endif
