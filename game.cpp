#include "game.h"

#include <cctype>
#include <cstdlib>
#include <iostream>
#include <new>

using namespace std;

string readLine(const string& prompt) {
    cout << prompt;

    string line;

    if (!getline(cin, line)) {
        // Завершаем программу, если ввод закрыт, чтобы не зациклиться.
        exit(0);
    }

    return line;
}

bool initPlayer(Player& player, const string& name) {
    player.name = name;
    player.x = 1;
    player.y = 1;
    player.team = new (nothrow) Pokemon[2];
    player.teamSize = 0;
    player.teamCapacity = 2;
    player.pokeballs = 5;
    player.potions = 3;
    player.depth = 1;
    player.steps = 0;
    player.caught = 0;

    if (player.team == nullptr) {
        player.teamCapacity = 0;
        return false;
    }

    return true;
}

void freePlayer(Player& player) {
    delete[] player.team;
    player.team = nullptr;
    player.teamSize = 0;
    player.teamCapacity = 0;
}

bool addToTeam(Player& player, const Pokemon& pokemon) {
    if (player.teamSize >= MAX_TEAM) {
        return false;
    }

    if (player.teamSize == player.teamCapacity) {
        int newCapacity = player.teamCapacity * 2;

        if (newCapacity > MAX_TEAM) {
            newCapacity = MAX_TEAM;
        }

        Pokemon* newTeam = new (nothrow) Pokemon[newCapacity];

        if (newTeam == nullptr) {
            return false;
        }

        // Копируем покемонов в новый, более вместительный массив.
        for (int i = 0; i < player.teamSize; i++) {
            newTeam[i] = player.team[i];
        }

        // Удаляем старый массив и запоминаем адрес нового.
        delete[] player.team;
        player.team = newTeam;
        player.teamCapacity = newCapacity;
    }

    player.team[player.teamSize] = pokemon;
    player.teamSize++;
    return true;
}

int firstAlive(const Player& player) {
    for (int i = 0; i < player.teamSize; i++) {
        if (player.team[i].hp > 0) {
            return i;
        }
    }

    return -1;
}

void printTeam(const Player& player) {
    cout << "Команда:\n";

    for (int i = 0; i < player.teamSize; i++) {
        const Pokemon& pokemon = player.team[i];

        cout << i + 1 << ") " << pokemon.name
                  << " (" << typeName(pokemon.type) << ")"
                  << " Ур. " << pokemon.level
                  << " HP " << pokemon.hp << "/" << pokemon.maxHp
                  << " " << healthBar(pokemon) << '\n';
    }
}

bool usePotion(Player& player, int index) {
    if (player.potions <= 0) {
        return false;
    }

    if (index < 0 || index >= player.teamSize) {
        return false;
    }

    Pokemon& pokemon = player.team[index];

    if (pokemon.hp <= 0 || pokemon.hp == pokemon.maxHp) {
        return false;
    }

    player.potions--;
    pokemon.hp += 12;

    if (pokemon.hp > pokemon.maxHp) {
        pokemon.hp = pokemon.maxHp;
    }

    cout << pokemon.name << " восстановил здоровье.\n";
    return true;
}

static char readCommand(const string& prompt) {
    string line = readLine(prompt);

    if (line.empty()) {
        return ' ';
    }

    return static_cast<char>(tolower(static_cast<unsigned char>(line[0])));
}

static int readMenuNumber(const string& prompt) {
    string line = readLine(prompt);

    // В меню используются числа от 0 до 6, поэтому достаточно одной цифры.
    if (line.length() != 1 || line[0] < '0' || line[0] > '9') {
        return -1;
    }

    return line[0] - '0';
}

void chooseStarter(Player& player) {
    cout << "Выберите стартового покемона:\n";

    for (int i = 0; i < 4; i++) {
        cout << i + 1 << ") " << SPECIES[i].name
                  << " — " << typeName(SPECIES[i].type) << '\n';
    }

    while (true) {
        int choice = readMenuNumber("Номер: ");

        if (choice >= 1 && choice <= 4) {
            Pokemon starter = createPokemon(choice - 1, 1);
            addToTeam(player, starter);
            return;
        }

        cout << "Введите число от 1 до 4.\n";
    }
}

void playerStatus(const Player& player) {
    cout << "Этаж " << player.depth
              << " | шаги " << player.steps
              << " | покеболы " << player.pokeballs
              << " | зелья " << player.potions
              << " | поймано " << player.caught << '\n';
}

static bool healMenu(Player& player) {
    printTeam(player);
    int choice = readMenuNumber("Кого лечить (номер, 0 — отмена): ");

    if (choice < 1 || choice > player.teamSize) {
        return false;
    }

    return usePotion(player, choice - 1);
}

static bool changeActivePokemon(Player& player, int& activeIndex) {
    printTeam(player);
    int choice = readMenuNumber("Кого выбрать (номер, 0 — отмена): ");

    if (choice < 1 || choice > player.teamSize) {
        cout << "Такого номера нет.\n";
        return false;
    }

    int newIndex = choice - 1;

    if (newIndex == activeIndex) {
        cout << "Этот покемон уже участвует в бою.\n";
        return false;
    }

    if (player.team[newIndex].hp <= 0) {
        cout << "Этот покемон без сознания.\n";
        return false;
    }

    activeIndex = newIndex;
    cout << player.team[activeIndex].name << " выходит на бой.\n";
    return true;
}

static bool throwPokeball(Player& player, Pokemon& wildPokemon, bool& turnUsed) {
    if (player.pokeballs <= 0) {
        cout << "Покеболов нет.\n";
        return false;
    }

    player.pokeballs--;

    int missingHp = wildPokemon.maxHp - wildPokemon.hp;
    int catchChance = 25 + missingHp * 65 / wildPokemon.maxHp;

    if (catchChance > 90) {
        catchChance = 90;
    }

    if (rand() % 100 < catchChance) {
        cout << "Пойман! Шанс был " << catchChance << "%.\n";

        if (addToTeam(player, wildPokemon)) {
            player.caught++;
            cout << "Покемон добавлен в команду.\n";
        } else {
            cout << "Команда полна, покемон отпущен.\n";
        }

        // Возвращаемся из боя сразу: массив команды мог переехать в памяти.
        return true;
    }

    cout << "Покемон вырвался (шанс " << catchChance << "%).\n";
    turnUsed = true;
    return false;
}

static void playerPokemonAttacks(Player& player, int activeIndex,
                                 Pokemon& wildPokemon) {
    int damage = calcDamage(player.team[activeIndex], wildPokemon);
    wildPokemon.hp -= damage;

    if (wildPokemon.hp < 0) {
        wildPokemon.hp = 0;
    }

    cout << "Нанесено урона: " << damage << ".\n";
}

static void printBattleStatus(const Player& player, int activeIndex,
                              const Pokemon& wildPokemon) {
    const Pokemon& playerPokemon = player.team[activeIndex];

    cout << "\n" << playerPokemon.name << " " << healthBar(playerPokemon)
              << " " << playerPokemon.hp << "/" << playerPokemon.maxHp
              << " | " << wildPokemon.name << " " << healthBar(wildPokemon)
              << " " << wildPokemon.hp << "/" << wildPokemon.maxHp << "\n";

    cout << "1 атака  2 покебол  3 зелье  4 смена  5 бежать\n";
}

static bool wildPokemonAttacks(Player& player, int& activeIndex,
                               const Pokemon& wildPokemon) {
    Pokemon& playerPokemon = player.team[activeIndex];
    int damage = calcDamage(wildPokemon, playerPokemon);
    playerPokemon.hp -= damage;

    if (playerPokemon.hp < 0) {
        playerPokemon.hp = 0;
    }

    cout << wildPokemon.name << " атакует: -" << damage << " HP.\n";

    if (playerPokemon.hp == 0) {
        cout << playerPokemon.name << " потерял сознание.\n";
        activeIndex = firstAlive(player);

        if (activeIndex == -1) {
            return false;
        }

        cout << player.team[activeIndex].name << " выходит на бой.\n";
    }

    return true;
}

static bool handleBattleCommand(Player& player, Pokemon& wildPokemon,
                                int& activeIndex, bool& turnUsed,
                                BattleResult& battleResult) {
    char command = readCommand("> ");

    if (command == '1') {
        playerPokemonAttacks(player, activeIndex, wildPokemon);
        turnUsed = true;
    } else if (command == '2') {
        if (throwPokeball(player, wildPokemon, turnUsed)) {
            battleResult = BATTLE_CAUGHT;
            return true;
        }
    } else if (command == '3') {
        if (player.potions <= 0) {
            cout << "Зелий нет.\n";
        } else if (healMenu(player)) {
            turnUsed = true;
        } else {
            cout << "Зелье не использовано.\n";
        }
    } else if (command == '4') {
        turnUsed = changeActivePokemon(player, activeIndex);
    } else if (command == '5') {
        if (rand() % 100 < 50) {
            cout << "Удалось убежать!\n";
            battleResult = BATTLE_FLED;
            return true;
        }

        cout << "Побег не удался.\n";
        turnUsed = true;
    } else {
        cout << "Неизвестная команда.\n";
    }

    return false;
}

BattleResult battle(Player& player, Pokemon wildPokemon) {
    cout << "Появился дикий " << wildPokemon.name
              << " (ур. " << wildPokemon.level << ")!\n";

    int activeIndex = firstAlive(player);

    while (wildPokemon.hp > 0) {
        if (activeIndex == -1) {
            return BATTLE_LOST;
        }

        printBattleStatus(player, activeIndex, wildPokemon);
        bool turnUsed = false;
        BattleResult result = BATTLE_WIN;

        if (handleBattleCommand(player, wildPokemon, activeIndex,
                                turnUsed, result)) {
            return result;
        }

        if (wildPokemon.hp == 0) {
            int experience = wildPokemon.level * 8;
            int levels = gainExp(player.team[activeIndex], experience);

            cout << "Победа! Получено опыта: " << experience
                      << ". Уровней получено: " << levels << ".\n";
            return BATTLE_WIN;
        }

        if (turnUsed) {
            if (!wildPokemonAttacks(player, activeIndex, wildPokemon)) {
                return BATTLE_LOST;
            }
        }
    }

    return BATTLE_WIN;
}

static void enterNextFloor(Player& player, Map& map) {
    player.depth++;
    player.x = 1;
    player.y = 1;

    for (int i = 0; i < player.teamSize; i++) {
        if (player.team[i].hp > 0) {
            player.team[i].hp += 3;

            if (player.team[i].hp > player.team[i].maxHp) {
                player.team[i].hp = player.team[i].maxHp;
            }
        }
    }

    generateMap(map);
    cout << "Вы спустились на этаж " << player.depth << ".\n";
}

static void collectItem(Player& player, Map& map) {
    if (rand() % 2 == 0) {
        player.potions++;
        cout << "Найдено зелье.\n";
    } else {
        player.pokeballs += 2;
        cout << "Найдены 2 покебола.\n";
    }

    map.cells[player.y][player.x] = FLOOR;
}

static bool randomEncounter(Player& player) {
    if (rand() % 100 >= 25) {
        return false;
    }

    int speciesIndex = rand() % SPECIES_COUNT;
    int level = player.depth + (rand() % 3) - 1;

    if (level < 1) {
        level = 1;
    }

    Pokemon wildPokemon = createPokemon(speciesIndex, level);
    BattleResult result = battle(player, wildPokemon);

    if (result == BATTLE_LOST) {
        cout << "Вся команда потеряла сознание. Забег окончен.\n";
        return true;
    }

    return false;
}

bool runGame(Player& player, Map& map) {
    while (true) {
        printMap(map, player.x, player.y);
        playerStatus(player);
        cout << "w/a/s/d — ход, t — команда, p — зелье, q — сохранить и выйти\n";

        char command = readCommand("> ");

        if (command == 'q') {
            return false;
        }

        if (command == 't') {
            printTeam(player);
            continue;
        }

        if (command == 'p') {
            int activeIndex = firstAlive(player);

            if (!usePotion(player, activeIndex)) {
                cout << "Сейчас нельзя использовать зелье.\n";
            }

            continue;
        }

        int nextX = player.x;
        int nextY = player.y;

        if (command == 'w') {
            nextY--;
        } else if (command == 's') {
            nextY++;
        } else if (command == 'a') {
            nextX--;
        } else if (command == 'd') {
            nextX++;
        } else {
            cout << "Неизвестная команда.\n";
            continue;
        }

        if (map.cells[nextY][nextX] == WALL) {
            cout << "Там стена.\n";
            continue;
        }

        player.x = nextX;
        player.y = nextY;
        player.steps++;

        if (map.cells[player.y][player.x] == ITEM) {
            collectItem(player, map);
        } else if (map.cells[player.y][player.x] == EXIT_CELL) {
            enterNextFloor(player, map);
        } else if (map.cells[player.y][player.x] == GRASS_CELL) {
            if (randomEncounter(player)) {
                return true;
            }
        }
    }
}
