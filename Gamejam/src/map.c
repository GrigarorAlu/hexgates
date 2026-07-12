#include "map.h"

#include "list.h"
#include "sprites.h"

#include <limits.h>             // Required for: INT_MAX
#include <stdlib.h>             // Required for: size_t, NULL
#include <stdio.h>              // Required for: file i/o
#include <string.h>             // Required for: memcpy()

#define COLOR_INACTIVE (Color){ 153, 153, 153, 255 }
#define COLOR_ACTIVE (Color){ 255, 255, 255, 255 }
#define COLOR_CURSOR (Color){ 0, 0, 0, 0 }
#define COLOR_OUTPUT_ENABLED (Color){ 51, 51, 51, 255 }
#define COLOR_OUTPUT_DISABLED (Color){ 153, 153, 153, 255 }

typedef struct Hex {
    char id;
    char farOutputMode;
    char nearOutputs;
    char farOutputs;
    
    char inputCount;
    bool isActive;
    bool isLevel;
} Hex;

DefineList(Hex, RowSide)
typedef struct Row {
    RowSide neg;
    RowSide pos;
} Row;

DefineList(Row, MapSide)
typedef struct Map {
    MapSide neg;
    MapSide pos;
} Map;

static const int speeds[] = { 2, 3, 6, 20, 30, 60 };

static Map map;

static int gridX;
static int gridY;
static int cursorX = INT_MAX;
static int cursorY = INT_MAX;
static int prevMouseCursorX;
static int prevMouseCursorY;
static int hexId;
static bool modifyOutputs;

static bool isRunning;
static int tickTimer;
static int currentSpeed;

extern const int screenWidth;
extern const int screenHeight;
extern const int mouseX;
extern const int mouseY;
extern const int pmouseX;
extern const int pmouseY;
extern bool isUiHovered;
extern bool isUiPressed;

static const char *const objectives[] = {
    "Connect input to\nthe output. Click\ninput purple cell\nto transmit the signal.",
    "Using yellow cell,\nmake so there is\nan output if less\nthan 2 inputs.",
    "Finish the 4-bit\nregister. Input order:\nread enable, serial\ndata, write enable."
};
static const char abilities[] = { 1, 3, 6 };
bool isSandbox;
int currentLevel;

bool DrawButton(const char *label, int x, int y, int w, int h, int textSize);

Hex nullHex;
static Hex *GetHex(int x, int y)
{
    Row *row = y < 0 ? MapSideGetPtr(&map.neg, -y - 1) : MapSideGetPtr(&map.pos, y);
    if (row == NULL) return &nullHex;

    Hex *hex = x < 0 ? RowSideGetPtr(&row->neg, -x - 1) : RowSideGetPtr(&row->pos, x);
    if (hex == NULL) return &nullHex;
    if (hex->id == 0) return &nullHex;
    return hex;
}

static void SetHex(int x, int y, char id)
{
    Row *row = y < 0 ? MapSideGetPtr(&map.neg, -y - 1) : MapSideGetPtr(&map.pos, y);
    if (row == NULL)
    {
        if (y < 0)
        {
            MapSideResize(&map.neg, -y);
            row = &map.neg.items[-y - 1];
        }
        else
        {
            MapSideResize(&map.pos, y + 1);
            row = &map.pos.items[y];
        }
    }

    Hex *hex = x < 0 ? RowSideGetPtr(&row->neg, -x - 1) : RowSideGetPtr(&row->pos, x);
    if (hex == NULL)
    {
        if (x < 0)
        {
            if (row->neg.items == NULL) row->neg = CreateRowSideFromData(NULL, -x);
            else RowSideResize(&row->neg, -x);
            hex = &row->neg.items[-x - 1];
        }
        else
        {
            if (row->pos.items == NULL) row->pos = CreateRowSideFromData(NULL, x + 1);
            else RowSideResize(&row->pos, x + 1);
            hex = &row->pos.items[x];
        }
    }

    hex->id = id;
}

static void PropagateOutputs(int x, int y, const Hex *hex)
{
    bool shouldOffset = y % 2;

    if (hex->nearOutputs & 1 << 0) GetHex(x + 1, y)->inputCount++;
    if (hex->nearOutputs & 1 << 1) GetHex(x + shouldOffset, y + 1)->inputCount++;
    if (hex->nearOutputs & 1 << 2) GetHex(x + shouldOffset - 1, y + 1)->inputCount++;
    if (hex->nearOutputs & 1 << 3) GetHex(x - 1, y)->inputCount++;
    if (hex->nearOutputs & 1 << 4) GetHex(x + shouldOffset - 1, y - 1)->inputCount++;
    if (hex->nearOutputs & 1 << 5) GetHex(x + shouldOffset, y - 1)->inputCount++;

    if (hex->farOutputMode == 0)
    {    
        if (hex->farOutputs & 1 << 0) GetHex(x + 2, y)->inputCount++;
        if (hex->farOutputs & 1 << 1) GetHex(x + 1, y + 2)->inputCount++;
        if (hex->farOutputs & 1 << 2) GetHex(x - 1, y + 2)->inputCount++;
        if (hex->farOutputs & 1 << 3) GetHex(x - 2, y)->inputCount++;
        if (hex->farOutputs & 1 << 4) GetHex(x - 1, y - 2)->inputCount++;
        if (hex->farOutputs & 1 << 5) GetHex(x + 1, y - 2)->inputCount++;
    }
    else
    {
        if (hex->farOutputs & 1 << 0) GetHex(x + shouldOffset + 1, y + 1)->inputCount++;
        if (hex->farOutputs & 1 << 1) GetHex(x, y + 2)->inputCount++;
        if (hex->farOutputs & 1 << 2) GetHex(x + shouldOffset - 2, y + 1)->inputCount++;
        if (hex->farOutputs & 1 << 3) GetHex(x + shouldOffset - 2, y - 1)->inputCount++;
        if (hex->farOutputs & 1 << 4) GetHex(x, y - 2)->inputCount++;
        if (hex->farOutputs & 1 << 5) GetHex(x + shouldOffset + 1, y - 1)->inputCount++;
    }
}

static void Activate(Hex *hex)
{
    switch (hex->id)
    {
    case HEX_MERGER:
        hex->isActive = hex->inputCount > 0;
        break;
    case HEX_TESTER:
        hex->isActive = hex->inputCount > 1;
        break;
    case HEX_INVERTER:
        hex->isActive = hex->inputCount == 0;
        break;
    case HEX_CHECKER:
        hex->isActive = hex->inputCount % 2;
        break;
    case HEX_TRIGGER:
        hex->isActive = hex->inputCount == 0 ? hex->isActive : !hex->isActive;
        break;
    case HEX_LOCKER:
        hex->isActive = hex->inputCount == 0 ? hex->isActive : hex->inputCount == 2;
        break;
    case HEX_READER:
        hex->isActive = hex->inputCount > 0;
        break;
    }

    hex->inputCount = 0;
}

static inline void TickMap()
{
    foreach (MapSideConstIterator, row, map.neg)
    {
        foreach (RowSideConstIterator, hex, row.val->neg) if (hex.val->isActive)
            PropagateOutputs(-hex.i - 1, -row.i - 1, hex.val);
        foreach (RowSideConstIterator, hex, row.val->pos) if (hex.val->isActive)
            PropagateOutputs(hex.i, -row.i - 1, hex.val);
    }
    foreach (MapSideConstIterator, row, map.pos)
    {
        foreach (RowSideConstIterator, hex, row.val->neg) if (hex.val->isActive)
            PropagateOutputs(-hex.i - 1, row.i, hex.val);
        foreach (RowSideConstIterator, hex, row.val->pos) if (hex.val->isActive)
            PropagateOutputs(hex.i, row.i, hex.val);
    }

    foreach (MapSideIterator, row, map.neg)
    {
        foreach (RowSideIterator, hex, row.val->neg) if (hex.val->id > 0)
            Activate(hex.val);
        foreach (RowSideIterator, hex, row.val->pos) if (hex.val->id > 0)
            Activate(hex.val);
    }
    foreach (MapSideIterator, row, map.pos)
    {
        foreach (RowSideIterator, hex, row.val->neg) if (hex.val->id > 0)
            Activate(hex.val);
        foreach (RowSideIterator, hex, row.val->pos) if (hex.val->id > 0)
            Activate(hex.val);
    }
}

void CreateEmptyMap()
{
    UnloadMap();

    map.neg = CreateMapSide();
    map.pos = CreateMapSide();

    isSandbox = true;
}

void LoadMap(const char *str, int level)
{
    UnloadMap();

    isSandbox = level == 0;
    currentLevel = level - 1;

    int compressedLen;
    char *compressed = DecodeDataBase64(str, &compressedLen);
    if (memcmp(compressed, "HEXGATES", 8) != 0)
    {
        MemFree(compressed);
        return;
    }

    int rawLen;
    short *raw = (short *)DecompressData(compressed + 8, compressedLen - 8, &rawLen);
    MemFree(compressed);

    short startY = raw[0];
    short endY = raw[1];
    if (startY < 0)
        map.neg = CreateMapSideFromData(NULL, -startY);
    if (endY > 0)
        map.pos = CreateMapSideFromData(NULL, endY);

    size_t pos = 2;
    for (short y = startY; y < endY; y++)
    {
        Row *row = y < 0 ? &map.neg.items[-y - 1] : &map.pos.items[y];

        short startX = raw[pos++];
        short endX = raw[pos++];
        if (startX < 0)
            row->neg = CreateRowSideFromData(NULL, -startX);
        if (endX > 0)
            row->pos = CreateRowSideFromData(NULL, endX);

        for (short x = startX; x < endX; x++)
        {
            unsigned short rawHex = raw[pos++];
            Hex *hex = x < 0 ? &row->neg.items[-x - 1] : &row->pos.items[x];
            int id = rawHex >> 13;
            *hex = (Hex){
                .id = id,
                .farOutputMode = rawHex >> 12 & 0b1,
                .nearOutputs = rawHex >> 6 & 0b111111,
                .farOutputs = rawHex >> 0 & 0b111111,
                .isLevel = !isSandbox && id > 0
            };
        }
    }
    
    MemFree(raw);
}

void UnloadMap()
{
    foreach (MapSideIterator, row, map.neg)
    {
        DestroyRowSide(&row.val->neg);
        DestroyRowSide(&row.val->pos);
    }
    DestroyMapSide(&map.neg);
    foreach (MapSideIterator, row, map.pos)
    {
        DestroyRowSide(&row.val->neg);
        DestroyRowSide(&row.val->pos);
    }
    DestroyMapSide(&map.pos);
    map = (Map){ 0 };
}

static inline unsigned short SaveHex(const Hex *hex)
{
    return hex->id << 13 | hex->farOutputMode << 12 | hex->nearOutputs << 6 | hex->farOutputs << 0;
}

static const char *SaveMap()
{
    size_t rawLen = 2;
    foreach (MapSideConstIterator, row, map.neg) rawLen += row.val->neg.len + row.val->pos.len + 2;
    foreach (MapSideConstIterator, row, map.pos) rawLen += row.val->neg.len + row.val->pos.len + 2;

    unsigned short *raw = malloc(rawLen * sizeof(unsigned short));
    raw[0] = -map.neg.len;
    raw[1] = map.pos.len;

    size_t pos = 2;
    foreach (MapSideConstIterator, row, map.neg)
    {
        raw[pos++] = -row.val->neg.len;
        raw[pos++] = row.val->pos.len;
        foreach (RowSideConstIterator, hex, row.val->neg)
            raw[pos++] = SaveHex(hex.val);
        foreach (RowSideConstIterator, hex, row.val->pos)
            raw[pos++] = SaveHex(hex.val);
    }
    foreach (MapSideConstIterator, row, map.pos)
    {
        raw[pos++] = -row.val->neg.len;
        raw[pos++] = row.val->pos.len;
        foreach (RowSideConstIterator, hex, row.val->neg)
            raw[pos++] = SaveHex(hex.val);
        foreach (RowSideConstIterator, hex, row.val->pos)
            raw[pos++] = SaveHex(hex.val);
    }

    int compressedLen;
    char *compressed = CompressData((char *)raw, rawLen * sizeof(unsigned short), &compressedLen);
    char *withSign = malloc(compressedLen + 8);
    memcpy(withSign, "HEXGATES", 8);
    memcpy(withSign + 8, compressed, compressedLen);
    MemFree(compressed);

    int base64Len;
    char *base64 = EncodeDataBase64(withSign, compressedLen + 8, &base64Len);
    return base64;
}

void DrawHex(int x, int y, int id, Color tint)
{
    int posY = y * (HEX_H - HEX_OFFSET_Y) - HEX_OFFSET_Y * 2;
    int posX = x * HEX_W + (y % 2 ? HEX_W / 2 : 0);
    DrawSprite(id, posX, posY, tint);
}

static void DrawGridHex(int x, int y, int id, Color tint)
{
    int posY = y * (HEX_H - HEX_OFFSET_Y) - HEX_OFFSET_Y * 2;
    int posX = x * HEX_W + (y % 2 ? HEX_W / 2 : 0);
    DrawSprite(id, posX + gridX, posY + gridY, tint);
}

static inline void DrawMapHex(int x, int y, const Hex *hex)
{
    Color color = hex->isActive ? COLOR_ACTIVE : COLOR_INACTIVE;
    int posY = y * (HEX_H - HEX_OFFSET_Y) - HEX_OFFSET_Y * 2 + gridY;
    int posX = x * HEX_W + (y % 2 ? HEX_W / 2 : 0) + gridX;
    DrawSprite(hex->id, posX, posY, color);
    for (char i = 0; i < 6; i++)
    {
        if (hex->nearOutputs >> i & 1)
            DrawSpriteMasked(HEX_ARROWS1, posX, posY, i, color);
        if (hex->farOutputs >> i & 1)
            DrawSpriteMasked(hex->farOutputMode == 0 ? HEX_ARROWS2 : HEX_ARROWS3, posX, posY, hex->farOutputMode == 0 ? i : i + 6, color);
    }
}

static inline void ResetHex(Hex *hex)
{
    hex->isActive = false;
    hex->inputCount = 0;
}

void DrawMapGrid(int gridX, int gridY)
{
    gridX = gridX % HEX_W - HEX_W * 2;
    gridY = gridY % (HEX_H * 2 - HEX_OFFSET_Y * 2) - HEX_H * 2;
    for (int y = 0; y < screenHeight / (HEX_H - HEX_OFFSET_Y) + 5; y++)
    {
        int posY = y * (HEX_H - HEX_OFFSET_Y) + gridY;
        int offsetX = (y % 2 ? HEX_W / 2 : 0) + gridX;
        for (int x = 0; x < screenWidth / HEX_W + 3; x++)
        {
            int posX = x * HEX_W + offsetX;
            DrawSprite(HEX_NULL, posX, posY, WHITE);
        }
    }
}

void DrawMap()
{
    if (IsKeyPressed(KEY_SPACE)) isRunning = !isRunning;
    if (IsKeyPressed(KEY_ENTER))
    { 
        foreach (MapSideIterator, row, map.neg)
        {
            foreach (RowSideIterator, hex, row.val->neg)
                ResetHex(hex.val);
            foreach (RowSideIterator, hex, row.val->pos)
                ResetHex(hex.val);
        }
        foreach (MapSideIterator, row, map.pos)
        {
            foreach (RowSideIterator, hex, row.val->neg)
                ResetHex(hex.val);
            foreach (RowSideIterator, hex, row.val->pos)
                ResetHex(hex.val);
        }
    }

    if (isRunning)
    {
        if (++tickTimer * speeds[currentSpeed] >= 60)
        {
            TickMap();
            tickTimer = 0;
        }
    }

    int translatedMouseX = mouseX - gridX;
    int translatedMouseY = mouseY - gridY + HEX_OFFSET_Y;
    
    int mouseCursorY = translatedMouseY / (HEX_H - HEX_OFFSET_Y);
    int relY = translatedMouseY % (HEX_H - HEX_OFFSET_Y) - HEX_H + HEX_OFFSET_Y + 1;
    if (translatedMouseY < 0)
    {
        mouseCursorY--;
        relY += HEX_H - HEX_OFFSET_Y;
    }
    int offsetX = mouseCursorY % 2 ? HEX_W / 2 : 0;
    int relX = (translatedMouseX - offsetX) % HEX_W - HEX_W / 2;
    if (translatedMouseX - offsetX < 0) relX += HEX_W;
    if (relY + (relX < 0 ? -relX : relX) / 2 > 0)
    {
        mouseCursorY++;
        offsetX = mouseCursorY % 2 ? HEX_W / 2 : 0;
    }
    int mouseCursorX = (translatedMouseX + HEX_W - offsetX) / HEX_W - 1;
    if (translatedMouseX + HEX_W - offsetX < 0) mouseCursorX--;

    bool shouldOffset = cursorY % 2;
    if ((mouseCursorX != prevMouseCursorX || mouseCursorY != prevMouseCursorY ||
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
        && !isUiHovered && !isUiPressed)
    {
        if (modifyOutputs)
        {
            Hex *hex = GetHex(cursorX, cursorY);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hex != &nullHex)
            {
                int deltaY = mouseCursorY - cursorY;
                int deltaX = mouseCursorX - cursorX;
                
                char oldNearOutputs = hex->nearOutputs;
                char oldFarOutputs = hex->farOutputs;

                if (deltaY == -1)
                {
                    if (deltaX == shouldOffset - 1) hex->nearOutputs ^= 1 << 4;
                    else if (deltaX == shouldOffset) hex->nearOutputs ^= 1 << 5;
                }
                else if (deltaY == 0)
                {
                    if (deltaX == -1) hex->nearOutputs ^= 1 << 3;
                    if (deltaX == 0) hex->farOutputMode = !hex->farOutputMode;
                    else if (deltaX == 1) hex->nearOutputs ^= 1 << 0;
                }
                else if (deltaY == 1)
                {
                    if (deltaX == shouldOffset - 1) hex->nearOutputs ^= 1 << 2;
                    else if (deltaX == shouldOffset) hex->nearOutputs ^= 1 << 1;
                }
                
                if (hex->farOutputMode == 0)
                {
                    if (deltaY == -2)
                    {
                        if (deltaX == -1) hex->farOutputs ^= 1 << 4;
                        else if (deltaX == 1) hex->farOutputs ^= 1 << 5;
                    }
                    else if (deltaY == 0)
                    {
                        if (deltaX == -2) hex->farOutputs ^= 1 << 3;
                        else if (deltaX == 2) hex->farOutputs ^= 1 << 0;
                    }
                    else if (deltaY == 2)
                    {
                        if (deltaX == -1) hex->farOutputs ^= 1 << 2;
                        else if (deltaX == 1) hex->farOutputs ^= 1 << 1;
                    }
                }
                else
                {
                    if (deltaY == -2)
                    {
                        if (deltaX == 0) hex->farOutputs ^= 1 << 4;
                    }
                    else if (deltaY == -1)
                    {
                        if (deltaX == shouldOffset - 2) hex->farOutputs ^= 1 << 3;
                        else if (deltaX == shouldOffset + 1) hex->farOutputs ^= 1 << 5;
                    }
                    else if (deltaY == 1)
                    {
                        if (deltaX == shouldOffset - 2) hex->farOutputs ^= 1 << 2;
                        else if (deltaX == shouldOffset + 1) hex->farOutputs ^= 1 << 0;
                    }
                    else if (deltaY == 2)
                    {
                        if (deltaX == 0) hex->farOutputs ^= 1 << 1;
                    }
                }

                if (oldNearOutputs == hex->nearOutputs && oldFarOutputs == hex->farOutputs) modifyOutputs = false;
            }
        }
        else
        {
            cursorX = mouseCursorX;
            cursorY = mouseCursorY;
            shouldOffset = cursorY % 2;
        }
    }

    hexId += (int)GetMouseWheelMove();
    if (hexId > 7) hexId = 7;
    if (hexId < 0) hexId = 0;
    if (!isSandbox && hexId > abilities[currentLevel]) hexId = abilities[currentLevel];

    for (char i = 1; i <= (isSandbox ? 7 : abilities[currentLevel]); i++) if (IsKeyPressed(KEY_ZERO + i)) hexId = i == hexId ? 0 : i;
    if (IsKeyPressed(KEY_GRAVE)) hexId = 0;

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT)) cursorX--;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) cursorX++;
    if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP)) cursorY--;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN)) cursorY++;
    
    if (IsKeyPressed(KEY_MINUS)) if (--currentSpeed < 0) currentSpeed = 6 - 1;
    if (IsKeyPressed(KEY_EQUAL)) if (++currentSpeed >= 6) currentSpeed = 0;

    if ((IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !isUiHovered && !isUiPressed) || IsKeyDown(KEY_Q))
    {
        Hex *hex = GetHex(cursorX, cursorY);
        if (!hex->isLevel && hexId > 0)
        {
            if (hexId == hex->id)
            {
                if (mouseCursorX == cursorX && mouseCursorY == cursorY && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                    !modifyOutputs) modifyOutputs = true;
            }
            else SetHex(cursorX, cursorY, hexId);
        }
        else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_Q))
            if (hex->id == HEX_READER) hex->isActive = !hex->isActive;
    }
    if ((IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && !isUiHovered && !isUiPressed) || IsKeyDown(KEY_R))
    {
        Hex *hex = GetHex(cursorX, cursorY);
        if (!hex->isLevel) *hex = (Hex){ 0 };
    }
    if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE))
    {
        gridX += mouseX - pmouseX;
        gridY += mouseY - pmouseY;
    }
    Hex *hoveredHex = GetHex(cursorX, cursorY);

    DrawMapGrid(gridX, gridY);

    foreach (MapSideConstIterator, row, map.neg)
    {
        foreach (RowSideConstIterator, hex, row.val->neg) if (hex.val->id > 0)
            DrawMapHex(-hex.i - 1, -row.i - 1, hex.val);
        foreach (RowSideConstIterator, hex, row.val->pos) if (hex.val->id > 0)
            DrawMapHex(hex.i, -row.i - 1, hex.val);
    }
    foreach (MapSideConstIterator, row, map.pos)
    {
        foreach (RowSideConstIterator, hex, row.val->neg) if (hex.val->id > 0)
            DrawMapHex(-hex.i - 1, row.i, hex.val);
        foreach (RowSideConstIterator, hex, row.val->pos) if (hex.val->id > 0)
            DrawMapHex(hex.i, row.i, hex.val);
    }

    DrawGridHex(cursorX, cursorY, HEX_CURSOR, BLACK);
    if (hoveredHex != &nullHex)
    {
        if (!hoveredHex->isLevel)
        {
            char *outputs = IsKeyDown(KEY_LEFT_SHIFT) ? &hoveredHex->farOutputs : &hoveredHex->nearOutputs;
            if (IsKeyPressed(KEY_D)) *outputs ^= 1 << 0;
            if (IsKeyPressed(KEY_X)) *outputs ^= 1 << 1;
            if (IsKeyPressed(KEY_Z)) *outputs ^= 1 << 2;
            if (IsKeyPressed(KEY_A)) *outputs ^= 1 << 3;
            if (IsKeyPressed(KEY_W)) *outputs ^= 1 << 4;
            if (IsKeyPressed(KEY_E)) *outputs ^= 1 << 5;
            if (IsKeyPressed(KEY_S)) hoveredHex->farOutputMode = !hoveredHex->farOutputMode;
            if (IsKeyPressed(KEY_LEFT_CONTROL))
            {
                hoveredHex->nearOutputs = 0;
                hoveredHex->farOutputs = 0;
                hoveredHex->farOutputMode = 0;
            }
        }

        DrawGridHex(cursorX + 1, cursorY, HEX_CURSOR,
            (hoveredHex->nearOutputs & 1 << 0) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
        DrawGridHex(cursorX + shouldOffset, cursorY + 1, HEX_CURSOR,
            (hoveredHex->nearOutputs & 1 << 1) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
        DrawGridHex(cursorX + shouldOffset - 1, cursorY + 1, HEX_CURSOR,
            (hoveredHex->nearOutputs & 1 << 2) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
        DrawGridHex(cursorX - 1, cursorY, HEX_CURSOR,
            (hoveredHex->nearOutputs & 1 << 3) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
        DrawGridHex(cursorX + shouldOffset - 1, cursorY - 1, HEX_CURSOR,
            (hoveredHex->nearOutputs & 1 << 4) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
        DrawGridHex(cursorX + shouldOffset, cursorY - 1, HEX_CURSOR,
            (hoveredHex->nearOutputs & 1 << 5) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
        
        if (hoveredHex->farOutputMode == 0)
        {
            DrawGridHex(cursorX + 2, cursorY, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 0) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
            DrawGridHex(cursorX + 1, cursorY + 2, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 1) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
            DrawGridHex(cursorX - 1, cursorY + 2, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 2) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
            DrawGridHex(cursorX - 2, cursorY, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 3) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
            DrawGridHex(cursorX - 1, cursorY - 2, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 4) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
            DrawGridHex(cursorX + 1, cursorY - 2, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 5) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
        }
        else
        {
            DrawGridHex(cursorX + shouldOffset + 1, cursorY + 1, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 0) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
            DrawGridHex(cursorX, cursorY + 2, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 1) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
            DrawGridHex(cursorX + shouldOffset - 2, cursorY + 1, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 2) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
            DrawGridHex(cursorX + shouldOffset - 2, cursorY - 1, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 3) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
            DrawGridHex(cursorX, cursorY - 2, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 4) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
            DrawGridHex(cursorX + shouldOffset + 1, cursorY - 1, HEX_CURSOR,
                (hoveredHex->farOutputs & 1 << 5) == 0 ? COLOR_OUTPUT_DISABLED : COLOR_OUTPUT_ENABLED);
        }
    }

    prevMouseCursorX = mouseCursorX;
    prevMouseCursorY = mouseCursorY;

    int uiH = (HEX_H - HEX_OFFSET_Y) * 7 / 2;
    int uiY = screenHeight - uiH;
    int buttonW = screenWidth / 6;
    int buttonH = uiH * 2 / 7;
    DrawRectangle(0, uiY, screenWidth, uiH, BLACK);
    isUiHovered = mouseY > uiY;

    if (isSandbox)
    {
        if (true)
        {
            DrawText("Download desktop build\nto save and share\nyour maps!", uiH / 7, uiY + uiH / 7, 10, WHITE);
        }
        else
        {
            if (DrawButton("LOAD", uiH / 7, uiY + uiH / 7, buttonW, buttonH, 10) || IsKeyPressed(KEY_COMMA))
                LoadMap(GetClipboardText(), 0);

            if (DrawButton("SAVE", uiH / 7, uiY + uiH * 4 / 7, buttonW, buttonH, 10) || IsKeyPressed(KEY_PERIOD))
                SetClipboardText(SaveMap());
        }
    }
    else DrawText(objectives[currentLevel], uiH / 7, uiY + uiH / 7, 10, WHITE);

    int hexSelectorX = (screenWidth - HEX_W * 4) / 2;
    int hexSelectorY = uiY + (uiH - (HEX_H * 2 - HEX_OFFSET_Y)) / 2;
    for (char i = 1; i <= 7; i++)
    {
        int x = hexSelectorX + (i - 1) / 2 * HEX_W + ((i - 1) % 2 ? HEX_W / 2 : 0);
        int y = hexSelectorY + (i % 2 ? 0 : HEX_H - HEX_OFFSET_Y);
        Color color = i == hexId ? COLOR_ACTIVE : COLOR_INACTIVE;
        DrawSprite(0, x, y, color);
        if (isSandbox || i <= abilities[currentLevel]) DrawSprite(i, x, y, color);
        if (i == hexId) DrawSprite(HEX_CURSOR, x, y, color);
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        int translatedMouseX = mouseX - hexSelectorX;
        int translatedMouseY = mouseY - hexSelectorY - HEX_OFFSET_Y;
        
        int mouseCursorY = translatedMouseY / (HEX_H - HEX_OFFSET_Y);
        int relY = translatedMouseY % (HEX_H - HEX_OFFSET_Y) - HEX_H + HEX_OFFSET_Y + 1;
        if (translatedMouseY < 0)
        {
            mouseCursorY--;
            relY += HEX_H - HEX_OFFSET_Y;
        }
        int offsetX = mouseCursorY % 2 ? HEX_W / 2 : 0;
        int relX = (translatedMouseX - offsetX) % HEX_W - HEX_W / 2;
        if (translatedMouseX - offsetX < 0) relX += HEX_W;
        if (relY + (relX < 0 ? -relX : relX) / 2 > 0) mouseCursorY++;
        int mouseCursorX = (translatedMouseX + HEX_W - (mouseCursorY % 2 ? HEX_W / 2 : 0)) / HEX_W - 1;

        if (mouseCursorX >= 0 && mouseCursorY >= 0 && mouseCursorX < 4 && mouseCursorY < 2)
        {
            int id = mouseCursorX * 2 + mouseCursorY + 1;
            if (isSandbox || id <= abilities[currentLevel]) hexId = id == hexId ? 0 : id;
        }
    }

    if (DrawButton(isRunning ? "RUNNING" : "PAUSED", screenWidth - buttonW - uiH / 7, uiY + uiH / 7, buttonW, buttonH, 10))
        isRunning = !isRunning;

    char speedText[10];
    sprintf(speedText, "%d TPS", speeds[currentSpeed]);
    if (DrawButton(speedText, screenWidth - buttonW - uiH / 7, uiY + uiH * 4 / 7, buttonW, buttonH, 10))
        currentSpeed++;

    if (currentSpeed >= 6) currentSpeed = 0;
}

