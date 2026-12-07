#include "map.h"

#include <cstdlib>
#include <iostream>
#include <new>

bool createMap(Map& map, int width, int height) {
    map.width = 0;
    map.height = 0;
    map.cells = nullptr;

    if (width < 5 || height < 5) {
        return false;
    }

    // Сначала выделяем массив указателей на строки карты.
    map.cells = new (std::nothrow) char*[height];

    if (map.cells == nullptr) {
        return false;
    }

    map.width = width;
    map.height = height;

    // Пока строки не созданы, записываем nullptr, чтобы их было безопасно удалить.
    for (int y = 0; y < height; y++) {
        map.cells[y] = nullptr;
    }

    for (int y = 0; y < height; y++) {
        map.cells[y] = new (std::nothrow) char[width];

        if (map.cells[y] == nullptr) {
            freeMap(map);
            return false;
        }
    }

    return true;
}

void freeMap(Map& map) {
    if (map.cells != nullptr) {
        for (int y = 0; y < map.height; y++) {
            delete[] map.cells[y];
        }

        delete[] map.cells;
    }

    map.width = 0;
    map.height = 0;
    map.cells = nullptr;
}

void generateMap(Map& map) {
    if (map.cells == nullptr) {
        return;
    }

    for (int y = 0; y < map.height; y++) {
        for (int x = 0; x < map.width; x++) {
            bool onEdge = x == 0 || y == 0 || x == map.width - 1 || y == map.height - 1;

            if (onEdge) {
                map.cells[y][x] = WALL;
            } else if (std::rand() % 100 < 43) {
                map.cells[y][x] = GRASS_CELL;
            } else {
                map.cells[y][x] = FLOOR;
            }
        }
    }

    // Этот коридор всегда соединяет старт и выход.
    for (int x = 1; x < map.width - 1; x++) {
        map.cells[1][x] = FLOOR;
    }

    for (int y = 1; y < map.height - 1; y++) {
        map.cells[y][map.width - 2] = FLOOR;
    }

    map.cells[1][1] = FLOOR;
    map.cells[map.height - 2][map.width - 2] = EXIT_CELL;

    // Добавляем на свободные клетки несколько предметов.
    for (int i = 0; i < 5; i++) {
        int x = 2 + std::rand() % (map.width - 4);
        int y = 2 + std::rand() % (map.height - 4);

        if (map.cells[y][x] == FLOOR) {
            map.cells[y][x] = ITEM;
        }
    }
}

void printMap(const Map& map, int playerX, int playerY) {
    for (int y = 0; y < map.height; y++) {
        for (int x = 0; x < map.width; x++) {
            if (x == playerX && y == playerY) {
                std::cout << '@';
            } else {
                std::cout << map.cells[y][x];
            }
        }

        std::cout << '\n';
    }
}
