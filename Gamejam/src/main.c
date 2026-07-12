/*******************************************************************************************
*
*   raylib gamejam submission
*
*   Code licensed under an unmodified zlib/libpng license, which is an OSI-certified,
*   BSD-like license that allows static linking with closed source software
*
*   Copyright (c) 2026 TODO (TODO)
*
********************************************************************************************/

#include <raylib.h>

#if defined(PLATFORM_WEB)
    #include <emscripten/emscripten.h>          // Emscripten library
#endif

#include <stdio.h>                              // Required for: printf()
#include <stdlib.h>                             // Required for: NULL
#include <string.h>                             // Required for:

#include "audio.h"
#include "list.h"
#include "map.h"
#include "sprites.h"

#define LEVEL_W 72
#define LEVEL_H 81
#define LEVEL_OFFSET_Y 18

#define SUPPORT_LOG_INFO
#if defined(SUPPORT_LOG_INFO)
    #define LOG(...) printf(__VA_ARGS__)
#else
    #define LOG(...)
#endif

typedef enum GameScene { 
    SCENE_TITLE, 
    SCENE_LEVELS,
    SCENE_GAME,
    SCENE_HELP
} GameScene;

const int screenWidth = 360;
const int screenHeight = 360;
const int screenScale = 2;
int frameCounter = 0;
int mouseX;
int mouseY;
int pmouseX;
int pmouseY;
bool isUiHovered;
bool isUiPressed;

static RenderTexture2D target = { 0 };

static GameScene scene;
static int helpScreen;

static float gridX;
static float gridY;
static Texture2D levelSprite;

static const char *levels[] =
{
    "SEVYR0FURVN9irkJADAQwwSpAhnCo3j/KW6UcE99LowQgsu+V++wrDZJFgFnmg8=",
    "SEVYR0FURVNti8EJADAIxCIUCqVDOIr7T+Eook/1HoEjBB77TlE8eYf97ZuBKOC9Dg==",
    "SEVYR0FURVN1jbsJACAMRK/WxhGudIwTHMD9q4xiIUGN+MJBivsAGZt0/BH3iefBVkr2Jn5ty9+I7hLRfUGmOrhVeO9HJg==",
    "SEVYR0FURVOzTEKgDAMBdAPborSI2RwcMzgAYJTxx6pRxNP0tFjyCdYBO1o3hJ+SAIEfNfYyL2G5uSfva520yM1cSjvD5vSobsQk94HZxYK2dUciGTRFrovWbGZ0pqUgAs="
};

static void UpdateDrawFrame();

bool DrawButton(const char *label, int x, int y, int w, int h, int textSize)
{
    bool hovered = mouseX > x && mouseY > y && mouseX < x + w && mouseY < y + h;
    if (hovered) isUiHovered = true;
    DrawRectangle(x, y, w, h, hovered ? GRAY : LIGHTGRAY);
    DrawText(label, x + (w - MeasureText(label, textSize)) / 2, y + (h - textSize) / 2, textSize, BLACK);
    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

int main()
{
#if !defined(_DEBUG)
    SetTraceLogLevel(LOG_NONE);
#endif

    InitWindow(screenWidth * screenScale, screenHeight * screenScale, "HexGates");
    SetExitKey(KEY_NULL);
    LoadSprites();
    LoadAudio();
    levelSprite = LoadTexture("res/level.png");
    
    target = LoadRenderTexture(screenWidth, screenHeight);
    SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);

#if defined(PLATFORM_WEB)
    emscripten_set_main_loop(UpdateDrawFrame, 60, 1);
#else
    SetTargetFPS(60);
    
    while (!WindowShouldClose()) 
    {
        UpdateDrawFrame();
    }
#endif
    
    UnloadRenderTexture(target);
    
    UnloadAudio();
    UnloadTexture(levelSprite);
    UnloadSprites();
    CloseWindow();

    return 0;
}

bool DrawLevelHex(int n)
{
    // static const int xMap[] = { 1, 2, 0, 1, 2, 1, 2 };
    // static const int yMap[] = { 0, 0, 1, 1, 1, 2, 2 };
    static const int xMap[] = { 1, 0, 1 };
    static const int yMap[] = { 0, 1, 1 };
    static const int paddingX = (screenWidth - LEVEL_W * 3) / 2;
    static const int paddingY = screenHeight / 3;

    int posY = yMap[n] * (LEVEL_H - LEVEL_OFFSET_Y) + paddingY;
    int posX = xMap[n] * LEVEL_W + (yMap[n] % 2 ? LEVEL_W / 2 : 0) + paddingX;

    bool hovered = mouseX > posX && mouseX < posX + LEVEL_W && mouseY > posY && mouseY < posY + LEVEL_H;
    if (hovered)
    {
        int relX = (mouseX - posX - LEVEL_W / 2) / 2;
        relX = relX > 0 ? -relX : relX;
        int relY = mouseY - posY;
        if (relY > LEVEL_OFFSET_Y) relY = LEVEL_H - relY;
        if (relX + relY < 0) hovered = false;
        else isUiHovered = true;
    }

    DrawTexture(levelSprite, posX, posY, hovered ? WHITE : (Color){ 153, 153, 153, 255 });
    const char text[2] = { '1' + n, '\0' };
    DrawText(text, posX + (LEVEL_W - MeasureText(text, 40)) / 2, posY + (LEVEL_H - 40) / 2, 40, BLACK);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void UpdateDrawFrame()
{
    pmouseX = mouseX;
    pmouseY = mouseY;
    mouseX = GetMouseX() / screenScale;
    mouseY = GetMouseY() / screenScale;

    frameCounter++;

    gridX -= 1.f;
    gridY -= .5f;

    BeginTextureMode(target);
    ClearBackground(RAYWHITE);

    switch (scene)
    {
        case SCENE_TITLE:
        {
            isUiHovered = false;
            DrawMapGrid((int)gridX, (int)gridY);
            DrawText("HexGates", (screenWidth - MeasureText("HexGates", 40)) / 2, screenHeight / 6, 40, BLACK);
            if (DrawButton("Levels", screenWidth / 4, screenHeight * 2 / 6, screenWidth / 2, screenHeight / 10, 20)) scene = SCENE_LEVELS;
            if (DrawButton("Sandbox", screenWidth / 4, screenHeight * 3 / 6, screenWidth / 2, screenHeight / 10, 20))
            {
                CreateEmptyMap();
                scene = SCENE_GAME;
                SetAudioTheme(THEME_GAME);
            }
            if (DrawButton("How To Play", screenWidth / 4, screenHeight * 4 / 6, screenWidth / 2, screenHeight / 10, 20)) scene = SCENE_HELP;
        } break;
        case SCENE_LEVELS:
        {
            isUiHovered = false;
            DrawMapGrid((int)gridX, (int)gridY);
            DrawText("HexGates", (screenWidth - MeasureText("HexGates", 40)) / 2, screenHeight / 6, 40, BLACK);

            for (int i = 0; i < 3; i++) if (DrawLevelHex(i))
            {
                LoadMap(levels[i], i + 1);
                scene = SCENE_GAME;
                SetAudioTheme(THEME_GAME);
            }
            if (DrawButton("<", 10, 10, 40, 40, 40))
                scene = SCENE_TITLE;
        } break;
        case SCENE_GAME:
        {
            DrawMap();
            if (DrawButton("<", 10, 10, 40, 40, 40))
            {
                scene = SCENE_TITLE;
                SetAudioTheme(THEME_MENU);
            }
        } break;
        case SCENE_HELP:
        {
            isUiHovered = false;
            switch (helpScreen)
            {
            case 0:
                DrawText("Tutorial", (screenWidth - MeasureText("Tutorial", 40)) / 2, 10, 40, BLACK);
                DrawText(
                    "To establish a connection between different regions\n"
                    "of a map, you have to do the following steps:\n\n"
                    "1. Select a hex type in the bottom part of the screen,\n"
                    "    using mouse wheel or digit keys on your keyboard;\n"
                    "2. Place it in a line to connect one place to another,\n"
                    "    using left mouse button or touch screen;\n"
                    "3. Assign outputs:\n"
                    "    a. On keyboard: use letters WEDXZA. LSHIFT allows\n"
                    "        to modify far outputs. Use S to switch mode.\n"
                    "        Press LCTRL to clear outputs.\n"
                    "    b. Using mouse/touch screen: select the same hex\n"
                    "        type as the hex you want to modify, press the\n"
                    "        desired hex on the map and start assigning\n"
                    "        outputs. Tap the hex again to switch mode.\n"
                    "        Tap any other area to finish modification.\n\n"
                    "To press a button (purple hex), clear selection by\n"
                    "pressing ~ keyboard key or try to select an already\n"
                    "selected hex type, and then press the desired button.\n",
                    40, 100, 10, BLACK
                );
                break;
            case 1:
                DrawText("Cells", (screenWidth - MeasureText("Cells", 40)) / 2, 10, 40, BLACK);
                DrawText(
                    "RED: activates on 1 or more inputs\n\n"
                    "ORANGE: activates on 2 or more inputs\n\n"
                    "YELLOW: activates when no inputs\n\n"
                    "GREEN: activates when odd count of inputs\n\n"
                    "CYAN: activates when 1 or more inputs and not active\n"
                    "       or no inputs and already active\n\n"
                    "BLUE: activates when 2 inputs and not active\n"
                    "       or no inputs and already active\n\n"
                    "PURPLE: activates when 1 or more inputs\n"
                    "       or toggled with mouse click\n\n",
                    40, 100, 10, BLACK
                );
                break;
            case 2:
                DrawText("Controls", (screenWidth - MeasureText("Controls", 40)) / 2, 10, 40, BLACK);
                DrawText(
                    "LMB / Q: draw hex\n"
                    "RMB / R: remove hex\n"
                    "1-7 / wheel: select hex\n"
                    "`/~: clear selection\n"
                    "MMB+drag: scroll map\n"
                    "ARROW KEYS: move cursor\n"
                    "DXZAWE: near output toggle\n"
                    "LSHIFT+DXZAWE: far output toggle\n"
                    "S: far output mode toggle\n"
                    "LCTRL: clear outputs\n"
                    "SPACE: pause/unpause simulation\n"
                    "-/+: change simulation speed\n"
                    ";/:: load map (sandbox only)\n"
                    "'/\": save map (sandbox only)\n",
                    40, 100, 10, BLACK
                );
                break;
            }
            if (DrawButton("<", 10, 10, 40, 40, 40))
                if (--helpScreen < 0)
                {
                    helpScreen = 0;
                    scene = SCENE_TITLE;
                }
            if (helpScreen < 2)
                if (DrawButton(">", screenWidth - 10 - 40, 10, 40, 40, 40))
                    helpScreen++;
        } break;
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        if (isUiHovered) isUiPressed = true;
    }
    else isUiPressed = false;
    
    EndTextureMode();

    DrawTexturePro(target.texture, (Rectangle){ 0, 0, (float)target.texture.width, -(float)target.texture.height },
        (Rectangle){ 0, 0, (float)target.texture.width * screenScale, (float)target.texture.height * screenScale }, (Vector2){ 0, 0 }, 0.0f, WHITE);
    
    EndDrawing();

    ProcessAudio();
}
