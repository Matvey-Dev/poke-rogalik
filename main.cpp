#include "raylib_ui.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include <cstdlib>
#include <ctime>

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    srand(static_cast<unsigned int>(time(nullptr)));
    return runRaylibGame();
}
