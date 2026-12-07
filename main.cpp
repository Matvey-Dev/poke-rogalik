#include "game.h"
#include "storage.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

static void cleanup(Player& player, Map& map) {
    freePlayer(player);
    freeMap(map);
}

static bool startNewGame(Player& player, Map& map) {
    std::string playerName = readLine("Имя тренера: ");

    if (playerName.empty()) {
        playerName = "Тренер";
    }

    if (!initPlayer(player, playerName)) {
        std::cout << "Не удалось выделить память для команды.\n";
        return false;
    }

    chooseStarter(player);

    if (!createMap(map)) {
        std::cout << "Не удалось создать карту.\n";
        freePlayer(player);
        return false;
    }

    generateMap(map);
    return true;
}

static void printMainMenu() {
    std::cout << "\n=== Поке-рогалик ===\n";
    std::cout << "1) Новая игра\n";
    std::cout << "2) Продолжить\n";
    std::cout << "3) Рекорды\n";
    std::cout << "0) Выход\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    while (true) {
        printMainMenu();
        std::string choice = readLine("> ");

        if (choice == "0") {
            break;
        }

        if (choice == "3") {
            printScores();
            continue;
        }

        Player player;
        player.team = nullptr;
        player.teamSize = 0;
        player.teamCapacity = 0;

        Map map;
        map.width = 0;
        map.height = 0;
        map.cells = nullptr;

        bool gameReady = false;

        if (choice == "1") {
            gameReady = startNewGame(player, map);
        } else if (choice == "2") {
            gameReady = loadGame(player, map);

            if (!gameReady) {
                std::cout << "Сохранение отсутствует или повреждено.\n";
            }
        } else {
            std::cout << "Неизвестный пункт меню.\n";
            continue;
        }

        if (!gameReady) {
            cleanup(player, map);
            continue;
        }

        bool playerLost = runGame(player, map);

        if (playerLost) {
            appendScore(player);
            std::remove("save.txt");
        } else if (!saveGame(player, map)) {
            std::cout << "Не удалось сохранить игру.\n";
        }

        cleanup(player, map);
    }

    return 0;
}
