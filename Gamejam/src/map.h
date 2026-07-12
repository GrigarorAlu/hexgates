/*
* TODO: license block
*/

#ifndef MAP_H
#define MAP_H

#include <raylib.h>             // Required for: bool, Color

void CreateEmptyMap();
void LoadMap(const char *str, int level);
void UnloadMap();

void DrawHex(int x, int y, int id, Color tint);
void DrawMapGrid(int gridX, int gridY);
void DrawMap();

#endif // MAP_H

