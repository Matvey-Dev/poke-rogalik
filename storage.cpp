#include "storage.h"
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>

bool saveGame(const Player& p, const Map& m, const char* file) {
    std::ofstream out(file);
    if (!out || !m.cells || !p.team) return false;
    out << "POKEROGLIK 1\n" << std::quoted(p.name) << '\n'
        << p.x << ' ' << p.y << ' ' << p.pokeballs << ' ' << p.potions << ' '
        << p.depth << ' ' << p.steps << ' ' << p.caught << ' ' << p.teamSize << '\n';
    for (int i=0;i<p.teamSize;++i) {
        const Pokemon& x=p.team[i];
        out << std::quoted(x.name) << ' ' << static_cast<int>(x.type) << ' '
            << x.level << ' ' << x.hp << ' ' << x.maxHp << ' ' << x.attack << ' ' << x.exp << '\n';
    }
    out << m.width << ' ' << m.height << '\n';
    for (int y=0;y<m.height;++y) for(int x=0;x<m.width;++x) out << m.cells[y][x];
    out << '\n'; return out.good();
}
static bool validCell(char c) { return c==WALL || c==FLOOR || c==GRASS_CELL || c==ITEM || c==EXIT_CELL; }
bool loadGame(Player& player, Map& map, const char* file) {
    std::ifstream in(file);
    std::string magic,name;
    int version=0,x=0,y=0,balls=0,potions=0,depth=0,steps=0,caught=0,size=0;
    if (!(in>>magic>>version) || magic!="POKEROGLIK" || version!=1 || !(in>>std::quoted(name)) ||
        !(in>>x>>y>>balls>>potions>>depth>>steps>>caught>>size) || size<1 || size>MAX_TEAM ||
        balls<0 || potions<0 || depth<1 || steps<0 || caught<0) return false;
    Player tmp{name, x,y,nullptr,0,size,balls,potions,depth,steps,caught};
    tmp.team=new(std::nothrow) Pokemon[size];
    if(!tmp.team) return false;
    for(int i=0;i<size;++i) {
        std::string pname; int type=0,level=0,hp=0,maxHp=0,attack=0,exp=0;
        if(!(in>>std::quoted(pname)>>type>>level>>hp>>maxHp>>attack>>exp) || type<0 || type>=TYPE_COUNT ||
           level<1 || maxHp<1 || hp<0 || hp>maxHp || attack<1 || exp<0) { freePlayer(tmp); return false; }
        tmp.team[i]={pname,static_cast<Type>(type),level,hp,maxHp,attack,exp}; ++tmp.teamSize;
    }
    int width=0,height=0;
    if(!(in>>width>>height) || width<5 || width>100 || height<5 || height>100 || x<1 || y<1 || x>=width-1 || y>=height-1) { freePlayer(tmp); return false; }
    Map tempMap{0,0,nullptr};
    if(!createMap(tempMap,width,height)) { freePlayer(tmp); return false; }
    for(int r=0;r<height;++r) for(int c=0;c<width;++c) {
        char cell=0; if(!(in>>cell) || !validCell(cell)) { freePlayer(tmp); freeMap(tempMap); return false; }
        tempMap.cells[r][c]=cell;
    }
    if(tempMap.cells[y][x]==WALL) { freePlayer(tmp); freeMap(tempMap); return false; }
    freePlayer(player); freeMap(map); player=tmp; map=tempMap;
    return true;
}
void appendScore(const Player& p,const char* file) {
    std::ofstream out(file,std::ios::app);
    if(out) out << p.name << " | этаж " << p.depth << " | поймано " << p.caught << " | шаги " << p.steps << '\n';
}
void printScores(const char* file) {
    std::ifstream in(file); std::string line;
    std::cout << "\n=== Рекорды ===\n";
    if(!in) { std::cout << "Рекордов пока нет.\n"; return; }
    while(std::getline(in,line)) std::cout << line << '\n';
}
