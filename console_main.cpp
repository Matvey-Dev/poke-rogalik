#ifdef _WIN32
#include <windows.h>
#endif

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iostream>

#include "game.h"
#include "storage.h"

using namespace std;

static void cleanup(Player& player, Map& map) {
    freePlayer(player);
    freeMap(map);
}

static bool startNewGame(Player& player, Map& map) {
    string playerName = readLine("Имя тренера: ");

    if (playerName.empty()) {
        playerName = "Тренер";
    }

    if (!initPlayer(player, playerName)) {
        cout << "Не удалось выделить память для команды.\n";
        return false;
    }

    chooseStarter(player);

    if (!createMap(map)) {
        cout << "Не удалось создать карту.\n";
        freePlayer(player);
        return false;
    }

    generateMap(map);
    return true;
}

static void printMainMenu() {
    cout << "\n=== Поке-рогалик ===\n";
    cout << "1) Новая игра\n";
    cout << "2) Продолжить\n";
    cout << "3) Рекорды\n";
    cout << "0) Выход\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    srand(static_cast<unsigned int>(time(nullptr)));

    while (true) {
        printMainMenu();
        string choice = readLine("> ");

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
                cout << "Сохранение отсутствует или повреждено.\n";
            }
        } else {
            cout << "Неизвестный пункт меню.\n";
            continue;
        }

        if (!gameReady) {
            cleanup(player, map);
            continue;
        }

        bool playerLost = runGame(player, map);

        if (playerLost) {
            appendScore(player);
            remove("save.txt");
        } else if (!saveGame(player, map)) {
            cout << "Не удалось сохранить игру.\n";
        }

        cleanup(player, map);
    }

    return 0;
}
