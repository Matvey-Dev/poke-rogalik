#include "pokemon.h"
#include <algorithm>
#include <cstdlib>

const Species SPECIES[] = {
    {"Иви", NORMAL, 20, 6}, {"Чармандер", FIRE, 18, 7},
    {"Сквиртл", WATER, 22, 6}, {"Бульбазавр", GRASS, 21, 6},
    {"Пикачу", ELECTRIC, 17, 8}, {"Раттата", NORMAL, 16, 5}
};
const int SPECIES_COUNT = static_cast<int>(sizeof(SPECIES) / sizeof(SPECIES[0]));
const double MULTIPLIER[TYPE_COUNT][TYPE_COUNT] = {
    {1,1,1,1,1}, {1,.5,.5,2,1}, {1,2,.5,.5,1},
    {1,.5,2,.5,1}, {1,1,2,.5,.5}
};
const Species* getSpecies(int index) {
    if (index < 0 || index >= SPECIES_COUNT) return nullptr;
    return &SPECIES[index];
}
Pokemon createPokemon(int speciesIndex, int level) {
    const Species* s = getSpecies(speciesIndex);
    if (!s) s = getSpecies(0);
    level = std::max(1, level);
    Pokemon p{s->name, s->type, level, s->baseHp + (level-1)*3,
              s->baseHp + (level-1)*3, s->baseAttack + (level-1), 0};
    return p;
}
int calcDamage(const Pokemon& attacker, const Pokemon& defender) {
    const double m = MULTIPLIER[attacker.type][defender.type];
    const int spread = 90 + std::rand() % 11;
    return std::max(1, static_cast<int>(attacker.attack * m * spread / 100.0));
}
int gainExp(Pokemon& p, int amount) {
    p.exp += std::max(0, amount);
    int levels = 0;
    while (p.exp >= p.level * 10) {
        p.exp -= p.level * 10;
        ++p.level; ++levels; p.maxHp += 3; p.hp += 3; ++p.attack;
    }
    return levels;
}
std::string typeName(Type type) {
    static const char* names[] = {"обычный", "огонь", "вода", "трава", "электричество"};
    if (type < NORMAL || type >= TYPE_COUNT) return "неизвестный";
    return names[type];
}
std::string healthBar(const Pokemon& p) {
    const int filled = p.maxHp > 0 ? std::max(0, std::min(10, p.hp * 10 / p.maxHp)) : 0;
    std::string bar = "[";
    for (int i=0; i<10; ++i) bar += (i < filled) ? '#' : '-';
    return bar + "]";
}
