/*
* TODO: license block
*/

#ifndef SPRITES_H
#define SPRITES_H

#include <raylib.h>             // Required for: Vector2, Rectangle, Color

#include <stdlib.h>             // Required for: size_t

#define HEX_W 24
#define HEX_H 27
#define HEX_OFFSET_Y 6
#define ATLAS_COLUMNS 4

typedef enum {
    HEX_NULL,
    HEX_MERGER,
    HEX_TESTER,
    HEX_INVERTER,
    HEX_CHECKER,
    HEX_TRIGGER,
    HEX_LOCKER,
    HEX_READER,
    HEX_ARROWS1,
    HEX_ARROWS2,
    HEX_ARROWS3,
    HEX_CURSOR,
    SPRITE_COUNT
} Sprites;

void LoadSprites();
void UnloadSprites();

void DrawSprite(size_t id, int x, int y, Color tint);
void DrawSpriteMasked(size_t id, int x, int y, size_t maskId, Color tint);

#endif // SPRITES_H

