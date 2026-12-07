#include "game.h"
#include "storage.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif

static void cleanup(Player& p, Map& m) { freePlayer(p); freeMap(m); }
static bool newRun(Player& p, Map& m) {
    std::string name=readLine("Имя тренера: ");
    if(name.empty()) name="Тренер";
    if(!initPlayer(p,name)) { std::cout << "Не удалось выделить память.\n"; return false; }
    chooseStarter(p);
    if(!createMap(m)) { std::cout << "Не удалось создать карту.\n"; freePlayer(p); return false; }
    generateMap(m); return true;
}
int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8); SetConsoleOutputCP(CP_UTF8);
#endif
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    while(true) {
        std::cout << "\n=== Поке-рогалик ===\n1) Новая игра\n2) Продолжить\n3) Рекорды\n0) Выход\n";
        const std::string choice=readLine("> ");
        if(choice=="0") break;
        if(choice=="3") { printScores(); continue; }
        Player player{}; Map map{0,0,nullptr}; bool ready=false;
        if(choice=="1") ready=newRun(player,map);
        else if(choice=="2") {
            ready=loadGame(player,map);
            if(!ready) std::cout << "Сохранение отсутствует или повреждено.\n";
        } else { std::cout << "Неизвестный пункт меню.\n"; continue; }
        if(!ready) { cleanup(player,map); continue; }
        const bool lost=runGame(player,map);
        if(lost) { appendScore(player); std::remove("save.txt"); }
        else if(!saveGame(player,map)) std::cout << "Не удалось сохранить игру.\n";
        cleanup(player,map);
    }
    return 0;
}
