#include "pokemon.h"

#include <cstdlib>

using namespace std;

const Species SPECIES[] = {
    {"Иви", NORMAL, 20, 6},
    {"Чармандер", FIRE, 18, 7},
    {"Сквиртл", WATER, 22, 6},
    {"Бульбазавр", GRASS, 21, 6},
    {"Пикачу", ELECTRIC, 17, 8},
    {"Раттата", NORMAL, 16, 5}
};

// В таблице видов шесть строк.
const int SPECIES_COUNT = 6;

// Строка — тип атаки, столбец — тип защищающегося покемона.
const double MULTIPLIER[TYPE_COUNT][TYPE_COUNT] = {
    {1.0, 1.0, 1.0, 1.0, 1.0},
    {1.0, 0.5, 0.5, 2.0, 1.0},
    {1.0, 2.0, 0.5, 0.5, 1.0},
    {1.0, 0.5, 2.0, 0.5, 1.0},
    {1.0, 1.0, 2.0, 0.5, 0.5}
};

const Species* getSpecies(int index) {
    if (index < 0 || index >= SPECIES_COUNT) {
        return nullptr;
    }

    return &SPECIES[index];
}

Pokemon createPokemon(int speciesIndex, int level) {
    const Species* species = getSpecies(speciesIndex);

    if (species == nullptr) {
        species = getSpecies(0);
    }

    if (level < 1) {
        level = 1;
    }

    Pokemon pokemon;
    pokemon.name = species->name;
    pokemon.type = species->type;
    pokemon.level = level;
    pokemon.maxHp = species->baseHp + (level - 1) * 3;
    pokemon.hp = pokemon.maxHp;
    pokemon.attack = species->baseAttack + level - 1;
    pokemon.exp = 0;

    return pokemon;
}

int calcDamage(const Pokemon& attacker, const Pokemon& defender) {
    double typeMultiplier = MULTIPLIER[attacker.type][defender.type];
    int randomPercent = 90 + rand() % 11;
    int damage = static_cast<int>(attacker.attack * typeMultiplier * randomPercent / 100.0);

    if (damage < 1) {
        damage = 1;
    }

    return damage;
}

int gainExp(Pokemon& pokemon, int amount) {
    if (amount > 0) {
        pokemon.exp += amount;
    }

    int levelsGained = 0;

    while (pokemon.exp >= pokemon.level * 10) {
        pokemon.exp -= pokemon.level * 10;
        pokemon.level++;
        pokemon.maxHp += 3;
        pokemon.hp += 3;
        pokemon.attack++;
        levelsGained++;
    }

    return levelsGained;
}

string typeName(Type type) {
    if (type == NORMAL) return "обычный";
    if (type == FIRE) return "огонь";
    if (type == WATER) return "вода";
    if (type == GRASS) return "трава";
    if (type == ELECTRIC) return "электричество";

    return "неизвестный";
}

string healthBar(const Pokemon& pokemon) {
    int filled = 0;

    if (pokemon.maxHp > 0) {
        filled = pokemon.hp * 10 / pokemon.maxHp;
    }

    if (filled < 0) filled = 0;
    if (filled > 10) filled = 10;

    string bar = "[";

    for (int i = 0; i < 10; i++) {
        if (i < filled) {
            bar += '#';
        } else {
            bar += '-';
        }
    }

    bar += ']';
    return bar;
}
