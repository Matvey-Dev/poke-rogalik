#ifndef POKE_GAME_H
#define POKE_GAME_H

#include "map.h"
#include "pokemon.h"
#include <string>

using namespace std;

const int MAX_TEAM = 6;

struct Player {
    string name;
    int x;
    int y;
    Pokemon* team;
    int teamSize;
    int teamCapacity;
    int pokeballs;
    int potions;
    int depth;
    int steps;
    int caught;
};

enum BattleResult {
    BATTLE_WIN,
    BATTLE_CAUGHT,
    BATTLE_FLED,
    BATTLE_LOST
};

string readLine(const string& prompt);
bool initPlayer(Player& player, const string& name);
void freePlayer(Player& player);
bool addToTeam(Player& player, const Pokemon& pokemon);
int firstAlive(const Player& player);
void printTeam(const Player& player);
bool usePotion(Player& player, int index);
void chooseStarter(Player& player);
void playerStatus(const Player& player);
BattleResult battle(Player& player, Pokemon wildPokemon);
bool runGame(Player& player, Map& map);

#endif
