#include "map.h"
#include <cstdlib>
#include <new>
#include <iostream>

bool createMap(Map& map, int width, int height) {
    map = {0, 0, nullptr};
    if (width < 5 || height < 5) return false;
    map.cells = new (std::nothrow) char*[height]{};
    if (!map.cells) return false;
    map.width = width; map.height = height;
    for (int y=0; y<height; ++y) {
        map.cells[y] = new (std::nothrow) char[width];
        if (!map.cells[y]) { freeMap(map); return false; }
    }
    return true;
}
void freeMap(Map& map) {
    if (map.cells) {
        for (int y=0; y<map.height; ++y) delete[] map.cells[y];
        delete[] map.cells;
    }
    map = {0, 0, nullptr};
}
void generateMap(Map& map) {
    if (!map.cells) return;
    for (int y=0; y<map.height; ++y) for (int x=0; x<map.width; ++x) {
        const bool edge = x==0 || y==0 || x==map.width-1 || y==map.height-1;
        map.cells[y][x] = edge ? WALL : (std::rand()%100 < 43 ? GRASS_CELL : FLOOR);
    }
    // Безопасный L-образный коридор гарантирует достижимость выхода.
    for (int x=1; x<map.width-1; ++x) map.cells[1][x] = FLOOR;
    for (int y=1; y<map.height-1; ++y) map.cells[y][map.width-2] = FLOOR;
    map.cells[1][1] = FLOOR;
    map.cells[map.height-2][map.width-2] = EXIT_CELL;
    for (int i=0; i<5; ++i) {
        const int x=2+std::rand()%(map.width-4), y=2+std::rand()%(map.height-4);
        if (map.cells[y][x] == FLOOR) map.cells[y][x] = ITEM;
    }
}
void printMap(const Map& map, int playerX, int playerY) {
    for (int y=0; y<map.height; ++y) {
        for (int x=0; x<map.width; ++x)
            std::cout << ((x==playerX && y==playerY) ? '@' : map.cells[y][x]);
        std::cout << '\n';
    }
}


