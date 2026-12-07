#include "storage.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <new>
#include <string>

static bool isValidCell(char cell) {
    if (cell == WALL) return true;
    if (cell == FLOOR) return true;
    if (cell == GRASS_CELL) return true;
    if (cell == ITEM) return true;
    if (cell == EXIT_CELL) return true;

    return false;
}

bool saveGame(const Player& player, const Map& map, const char* file) {
    std::ofstream output(file);

    if (!output || map.cells == nullptr || player.team == nullptr) {
        return false;
    }

    // Версия 2 хранит имена отдельными строками, поэтому в них могут быть пробелы.
    output << "POKEROGLIK 2\n";
    output << player.name << '\n';
    output << player.x << ' ' << player.y << ' '
           << player.pokeballs << ' ' << player.potions << ' '
           << player.depth << ' ' << player.steps << ' '
           << player.caught << ' ' << player.teamSize << '\n';

    for (int i = 0; i < player.teamSize; i++) {
        const Pokemon& pokemon = player.team[i];

        output << pokemon.name << '\n';
        output << static_cast<int>(pokemon.type) << ' '
               << pokemon.level << ' '
               << pokemon.hp << ' '
               << pokemon.maxHp << ' '
               << pokemon.attack << ' '
               << pokemon.exp << '\n';
    }

    output << map.width << ' ' << map.height << '\n';

    for (int y = 0; y < map.height; y++) {
        for (int x = 0; x < map.width; x++) {
            output << map.cells[y][x];
        }

        output << '\n';
    }

    return output.good();
}

static bool loadPlayerData(std::ifstream& input, Player& loadedPlayer) {
    if (!std::getline(input, loadedPlayer.name) || loadedPlayer.name.empty()) {
        return false;
    }

    int teamCount = 0;

    if (!(input >> loadedPlayer.x >> loadedPlayer.y
                 >> loadedPlayer.pokeballs >> loadedPlayer.potions
                 >> loadedPlayer.depth >> loadedPlayer.steps
                 >> loadedPlayer.caught >> teamCount)) {
        return false;
    }

    if (loadedPlayer.pokeballs < 0 || loadedPlayer.potions < 0
        || loadedPlayer.depth < 1 || loadedPlayer.steps < 0
        || loadedPlayer.caught < 0 || teamCount < 1 || teamCount > MAX_TEAM) {
        return false;
    }

    input.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    loadedPlayer.team = new (std::nothrow) Pokemon[teamCount];

    if (loadedPlayer.team == nullptr) {
        return false;
    }

    loadedPlayer.teamCapacity = teamCount;
    loadedPlayer.teamSize = 0;

    for (int i = 0; i < teamCount; i++) {
        Pokemon pokemon;
        int typeNumber = 0;

        if (!std::getline(input, pokemon.name) || pokemon.name.empty()) {
            return false;
        }

        if (!(input >> typeNumber >> pokemon.level >> pokemon.hp
                     >> pokemon.maxHp >> pokemon.attack >> pokemon.exp)) {
            return false;
        }

        if (typeNumber < 0 || typeNumber >= TYPE_COUNT
            || pokemon.level < 1 || pokemon.maxHp < 1
            || pokemon.hp < 0 || pokemon.hp > pokemon.maxHp
            || pokemon.attack < 1 || pokemon.exp < 0) {
            return false;
        }

        pokemon.type = static_cast<Type>(typeNumber);
        loadedPlayer.team[i] = pokemon;
        loadedPlayer.teamSize++;

        input.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    return true;
}

static bool loadMapData(std::ifstream& input, const Player& player, Map& loadedMap) {
    int mapWidth = 0;
    int mapHeight = 0;

    if (!(input >> mapWidth >> mapHeight)) {
        return false;
    }

    if (mapWidth < 5 || mapWidth > 100 || mapHeight < 5 || mapHeight > 100
        || player.x < 1 || player.x >= mapWidth - 1
        || player.y < 1 || player.y >= mapHeight - 1) {
        return false;
    }

    input.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    if (!createMap(loadedMap, mapWidth, mapHeight)) {
        return false;
    }

    for (int y = 0; y < mapHeight; y++) {
        std::string row;

        if (!std::getline(input, row) || static_cast<int>(row.length()) != mapWidth) {
            return false;
        }

        for (int x = 0; x < mapWidth; x++) {
            if (!isValidCell(row[x])) {
                return false;
            }

            loadedMap.cells[y][x] = row[x];
        }
    }

    if (loadedMap.cells[player.y][player.x] == WALL) {
        return false;
    }

    return true;
}

bool loadGame(Player& player, Map& map, const char* file) {
    std::ifstream input(file);
    std::string fileName;
    int version = 0;

    if (!(input >> fileName >> version)) {
        return false;
    }

    if (fileName != "POKEROGLIK" || version != 2) {
        return false;
    }

    input.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    Player loadedPlayer;
    loadedPlayer.team = nullptr;
    loadedPlayer.teamSize = 0;
    loadedPlayer.teamCapacity = 0;

    Map loadedMap;
    loadedMap.width = 0;
    loadedMap.height = 0;
    loadedMap.cells = nullptr;

    if (!loadPlayerData(input, loadedPlayer)) {
        freePlayer(loadedPlayer);
        return false;
    }

    if (!loadMapData(input, loadedPlayer, loadedMap)) {
        freePlayer(loadedPlayer);
        freeMap(loadedMap);
        return false;
    }

    // После присваивания массивы принадлежат player и map.
    freePlayer(player);
    freeMap(map);
    player = loadedPlayer;
    map = loadedMap;

    return true;
}

void appendScore(const Player& player, const char* file) {
    std::ofstream output(file, std::ios::app);

    if (output) {
        output << player.name
               << " | этаж " << player.depth
               << " | поймано " << player.caught
               << " | шаги " << player.steps << '\n';
    }
}

void printScores(const char* file) {
    std::ifstream input(file);
    std::string line;

    std::cout << "\n=== Рекорды ===\n";

    if (!input) {
        std::cout << "Рекордов пока нет.\n";
        return;
    }

    while (std::getline(input, line)) {
        std::cout << line << '\n';
    }
}
