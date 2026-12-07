#ifndef POKE_STORAGE_H
#define POKE_STORAGE_H

#include "game.h"

using namespace std;

bool saveGame(const Player& player, const Map& map, const char* file = "save.txt");
bool loadGame(Player& player, Map& map, const char* file = "save.txt");
void appendScore(const Player& player, const char* file = "scores.txt");
void printScores(const char* file = "scores.txt");

#endif
