#ifndef POKEMON_H
#define POKEMON_H

#include <string>

using namespace std;

enum Type {
    NORMAL,
    FIRE,
    WATER,
    GRASS,
    ELECTRIC,
    TYPE_COUNT
};

struct Species {
    const char* name;
    Type type;
    int baseHp;
    int baseAttack;
};

struct Pokemon {
    string name;
    Type type;
    int level;
    int hp;
    int maxHp;
    int attack;
    int exp;
};

extern const Species SPECIES[];
extern const int SPECIES_COUNT;
extern const double MULTIPLIER[TYPE_COUNT][TYPE_COUNT];

const Species* getSpecies(int index);
Pokemon createPokemon(int speciesIndex, int level);
int calcDamage(const Pokemon& attacker, const Pokemon& defender);
int gainExp(Pokemon& pokemon, int amount);
string typeName(Type type);
string healthBar(const Pokemon& pokemon);

#endif
