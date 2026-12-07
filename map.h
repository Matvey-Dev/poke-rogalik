#ifndef POKE_MAP_H
#define POKE_MAP_H
const int MAP_WIDTH = 20;
const int MAP_HEIGHT = 10;
const char WALL = '#', FLOOR = '.', GRASS_CELL = ',', ITEM = '!', EXIT_CELL = '>';
struct Map { int width; int height; char** cells; };
bool createMap(Map& map, int width = MAP_WIDTH, int height = MAP_HEIGHT);
void freeMap(Map& map);
void generateMap(Map& map);
void printMap(const Map& map, int playerX, int playerY);
#endif
