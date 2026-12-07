#include "game.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <new>
#include <iostream>
#include <limits>

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) std::exit(0);
    return line;
}
bool initPlayer(Player& p, const std::string& name) {
    p = {name, 1, 1, new (std::nothrow) Pokemon[2], 0, 2, 5, 3, 1, 0, 0};
    if (!p.team) { p.teamCapacity=0; return false; }
    return true;
}
void freePlayer(Player& p) {
    delete[] p.team; p.team=nullptr; p.teamSize=0; p.teamCapacity=0;
}
bool addToTeam(Player& p, const Pokemon& pokemon) {
    if (p.teamSize >= MAX_TEAM) return false;
    if (p.teamSize == p.teamCapacity) {
        const int cap=std::min(MAX_TEAM, std::max(2, p.teamCapacity*2));
        Pokemon* bigger=new (std::nothrow) Pokemon[cap];
        if (!bigger) return false;
        for (int i=0; i<p.teamSize; ++i) bigger[i]=p.team[i];
        delete[] p.team; p.team=bigger; p.teamCapacity=cap;
    }
    p.team[p.teamSize++]=pokemon;
    return true;
}
int firstAlive(const Player& p) {
    for (int i=0; i<p.teamSize; ++i) if (p.team[i].hp>0) return i;
    return -1;
}
void printTeam(const Player& p) {
    std::cout << "Команда:\n";
    for (int i=0; i<p.teamSize; ++i) {
        const Pokemon& m=p.team[i];
        std::cout << i+1 << ") " << m.name << " (" << typeName(m.type) << ") Ур. "
                  << m.level << " HP " << m.hp << '/' << m.maxHp << ' ' << healthBar(m) << '\n';
    }
}
bool usePotion(Player& p, int index) {
    if (p.potions<=0 || index<0 || index>=p.teamSize || p.team[index].hp<=0 ||
        p.team[index].hp>=p.team[index].maxHp) return false;
    --p.potions; p.team[index].hp=std::min(p.team[index].maxHp,p.team[index].hp+12);
    std::cout << p.team[index].name << " восстановил здоровье.\n";
    return true;
}
void chooseStarter(Player& p) {
    std::cout << "Выберите стартового покемона:\n";
    for (int i=0;i<4;++i) std::cout << i+1 << ") " << SPECIES[i].name << " — " << typeName(SPECIES[i].type) << '\n';
    while (true) {
        const std::string s=readLine("Номер: ");
        if (s.size()==1 && s[0]>='1' && s[0]<='4') {
            addToTeam(p,createPokemon(s[0]-'1',1)); return;
        }
        std::cout << "Введите число от 1 до 4.\n";
    }
}
void playerStatus(const Player& p) {
    std::cout << "Этаж " << p.depth << " | шаги " << p.steps << " | покеболы " << p.pokeballs
              << " | зелья " << p.potions << " | поймано " << p.caught << '\n';
}
static bool healMenu(Player& p) {
    printTeam(p); const std::string s=readLine("Кого лечить (номер, 0 — отмена): ");
    if (s=="0") return false;
    try { size_t n=0; const int i=std::stoi(s,&n)-1;
        if (n!=s.size()) return false;
        return usePotion(p,i);
    } catch (...) { return false; }
}
static int livingCount(const Player& p) { int n=0; for(int i=0;i<p.teamSize;++i) if(p.team[i].hp>0) ++n; return n; }
BattleResult battle(Player& p, Pokemon wild) {
    std::cout << "Появился дикий " << wild.name << " (ур. " << wild.level << ")!\n";
    int active=firstAlive(p);
    while (active>=0 && wild.hp>0) {
        std::cout << "\n" << p.team[active].name << ' ' << healthBar(p.team[active]) << ' '
                  << p.team[active].hp << '/' << p.team[active].maxHp << " | " << wild.name << ' '
                  << healthBar(wild) << ' ' << wild.hp << '/' << wild.maxHp << "\n"
                  << "1 атака  2 покебол  3 зелье  4 смена  5 бежать\n";
        const std::string s=readLine("> "); const char c=s.empty()?' ':static_cast<char>(std::tolower(static_cast<unsigned char>(s[0])));
        bool turn=false;
        if (c=='1') {
            const int d=calcDamage(p.team[active],wild); wild.hp=std::max(0,wild.hp-d);
            std::cout << "Нанесено урона: " << d << ".\n"; turn=true;
        } else if (c=='2') {
            if (p.pokeballs<=0) std::cout << "Покеболов нет.\n";
            else { --p.pokeballs; const int chance=std::min(90,25+(wild.maxHp-wild.hp)*65/wild.maxHp);
                if (std::rand()%100<chance) {
                    std::cout << "Пойман! Шанс был " << chance << "%.\n";
                    if (addToTeam(p,wild)) { ++p.caught; std::cout << "Покемон добавлен в команду.\n"; }
                    else std::cout << "Команда полна: покемон отпущен.\n";
                    return BATTLE_CAUGHT;
                }
                std::cout << "Покемон вырвался (шанс " << chance << "%).\n"; turn=true;
            }
        } else if (c=='3') {
            if (p.potions<=0) std::cout << "Зелий нет.\n";
            else if (healMenu(p)) turn=true;
            else std::cout << "Зелье не использовано.\n";
        } else if (c=='4') {
            printTeam(p); const std::string n=readLine("Номер покемона (0 — отмена): ");
            try { size_t used=0; int idx=std::stoi(n,&used)-1;
                if (used==n.size() && idx>=0 && idx<p.teamSize && idx!=active && p.team[idx].hp>0) { active=idx; turn=true; }
                else std::cout << "Нельзя выбрать этого покемона.\n";
            } catch (...) { std::cout << "Введите номер из списка.\n"; }
        } else if (c=='5') {
            if (std::rand()%100<50) { std::cout << "Удалось убежать!\n"; return BATTLE_FLED; }
            std::cout << "Побег не удался.\n"; turn=true;
        } else std::cout << "Неизвестная команда.\n";
        if (wild.hp<=0) {
            const int levels=gainExp(p.team[active], wild.level*8);
            std::cout << "Победа! Получено опыта: " << wild.level*8 << ". Уровней получено: " << levels << ".\n";
            return BATTLE_WIN;
        }
        if (turn) {
            const int d=calcDamage(wild,p.team[active]);
            p.team[active].hp=std::max(0,p.team[active].hp-d);
            std::cout << wild.name << " атакует: -" << d << " HP.\n";
            if (p.team[active].hp==0) {
                std::cout << p.team[active].name << " потерял сознание.\n";
                active=firstAlive(p);
                if (active<0) return BATTLE_LOST;
                std::cout << p.team[active].name << " выходит на бой.\n";
            }
        }
    }
    return livingCount(p)==0 ? BATTLE_LOST : BATTLE_WIN;
}
static bool enterFloor(Player& p, Map& map) {
    ++p.depth; p.x=1; p.y=1;
    for (int i=0;i<p.teamSize;++i) if (p.team[i].hp>0) p.team[i].hp=std::min(p.team[i].maxHp,p.team[i].hp+3);
    generateMap(map); std::cout << "Вы спустились на этаж " << p.depth << ".\n"; return true;
}
static void pickup(Player& p, Map& map) {
    if (std::rand()%2) { p.pokeballs+=2; std::cout << "Найдены 2 покебола.\n"; }
    else { ++p.potions; std::cout << "Найдено зелье.\n"; }
    map.cells[p.y][p.x]=FLOOR;
}
static void randomEncounter(Player& p) {
    if (std::rand()%100>=25) return;
    const int species=std::rand()%SPECIES_COUNT;
    const int level=std::max(1,p.depth+(std::rand()%3)-1);
    BattleResult result=battle(p,createPokemon(species,level));
    if (result==BATTLE_LOST) std::cout << "Вся команда потеряла сознание. Забег окончен.\n";
}
bool runGame(Player& p, Map& map) {
    while (true) {
        printMap(map,p.x,p.y); playerStatus(p);
        std::cout << "w/a/s/d — ход, t — команда, p — зелье, q — сохранить и выйти\n";
        const std::string s=readLine("> "); const char c=s.empty()?' ':static_cast<char>(std::tolower(static_cast<unsigned char>(s[0])));
        if (c=='q') return false;
        if (c=='t') { printTeam(p); continue; }
        if (c=='p') { if (!usePotion(p,firstAlive(p))) std::cout << "Сейчас нельзя использовать зелье.\n"; continue; }
        int nx=p.x,ny=p.y;
        if(c=='w')--ny; else if(c=='s')++ny; else if(c=='a')--nx; else if(c=='d')++nx;
        else { std::cout << "Неизвестная команда.\n"; continue; }
        if(map.cells[ny][nx]==WALL) { std::cout << "Там стена.\n"; continue; }
        p.x=nx;p.y=ny;++p.steps;
        if(map.cells[ny][nx]==ITEM) pickup(p,map);
        else if(map.cells[ny][nx]==EXIT_CELL) enterFloor(p,map);
        else if(map.cells[ny][nx]==GRASS_CELL) {
            randomEncounter(p);
            if(firstAlive(p)<0) return true;
        }
    }
}


