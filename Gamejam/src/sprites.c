#include "sprites.h"

#include <raylib.h>

#include <assert.h>             // Required for: assert()
#include <stdlib.h>             // Required for: size_t

static const Rectangle masks[] =
{
    {18, 11, 4, 5},
    {14, 17, 4, 4},
    {6, 17, 4, 4},
    {2, 11, 4, 5},
    {6, 6, 4, 4},
    {14, 6, 4, 4},
    {17, 15, 3, 3},
    {10, 18, 4, 4},
    {4, 15, 3, 3},
    {4, 9, 3, 3},
    {10, 5, 4, 4},
    {17, 9, 3, 3}
};

static Texture2D atlas;

void LoadSprites()
{
    atlas = LoadTexture("res/sprites.png");
    assert(IsTextureValid(atlas));
    SetTextureFilter(atlas, TEXTURE_FILTER_POINT);
}

void UnloadSprites()
{
    UnloadTexture(atlas);
}

void DrawSprite(size_t id, int x, int y, Color tint)
{
    DrawTextureRec(
        atlas,
        (Rectangle){
            id % ATLAS_COLUMNS * HEX_W,
            id / ATLAS_COLUMNS * HEX_H,
            HEX_W,
            HEX_H
        },
        (Vector2){ x, y },
        tint
    );
}

void DrawSpriteMasked(size_t id, int x, int y, size_t maskId, Color tint)
{
    DrawTextureRec(
        atlas,
        (Rectangle){
            id % ATLAS_COLUMNS * HEX_W + masks[maskId].x,
            id / ATLAS_COLUMNS * HEX_H + masks[maskId].y,
            masks[maskId].width,
            masks[maskId].height
        },
        (Vector2){ x + masks[maskId].x, y + masks[maskId].y },
        tint
    );
}

