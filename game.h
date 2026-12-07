#ifndef POKE_GAME_H
#define POKE_GAME_H
#include "map.h"
#include "pokemon.h"
#include <string>
const int MAX_TEAM = 6;
struct Player {
    std::string name; int x, y; Pokemon* team; int teamSize, teamCapacity;
    int pokeballs, potions, depth, steps, caught;
};
enum BattleResult { BATTLE_WIN, BATTLE_CAUGHT, BATTLE_FLED, BATTLE_LOST };
std::string readLine(const std::string& prompt);
bool initPlayer(Player& p, const std::string& name);
void freePlayer(Player& p);
bool addToTeam(Player& p, const Pokemon& pokemon);
int firstAlive(const Player& p);
void printTeam(const Player& p);
bool usePotion(Player& p, int index);
void chooseStarter(Player& p);
void playerStatus(const Player& p);
BattleResult battle(Player& p, Pokemon wild);
bool runGame(Player& p, Map& map);
#endif
