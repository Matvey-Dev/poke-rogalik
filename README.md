# Поке-рогалик (C++17)

Консольная игра по ТЗ итогового проекта МДК.01.05. В игре есть процедурные этажи с гарантированным коридором к выходу, встречи в траве, бой с пятью действиями, типы и множители урона, опыт, уровни, команда с динамическим массивом (не более шести существ), предметы, сохранение, загрузка, таблица результатов и permadeath.

## Сборка

```sh
g++ -std=c++17 -Wall -Wextra main.cpp pokemon.cpp map.cpp game.cpp storage.cpp -o pokerogalik
```

Для Windows используйте консоль проекта Visual Studio с кодировкой UTF-8. Все файлы исходников сохранены в UTF-8.

## Управление

На карте: `w/a/s/d` — ходить, `t` — показать команду, `p` — применить зелье, `q` — сохранить и выйти. В бою: `1` атака, `2` покебол, `3` зелье, `4` сменить покемона, `5` бежать.

## Модули

- `pokemon.h/.cpp` — виды, типы, урон, опыт и здоровье.
- `map.h/.cpp` — динамическая карта и генерация этажа.
- `game.h/.cpp` — тренер, команда, ходьба, предметы и бой.
- `storage.h/.cpp` — текстовое сохранение и рекорды.
- `main.cpp` — меню и жизненный цикл игры.

`Map` владеет своим `char**`; не копируйте её присваиванием в пользовательском коде. Перед загрузкой нового сохранения текущие данные освобождаются. Расширение `team` делает прежние указатели на его элементы недействительными.

## Visual Studio Code (Windows)

Install the Microsoft C/C++ extension (`ms-vscode.cpptools`) and open this project folder in VS Code. Press `Ctrl+Shift+B` to build with the installed Visual Studio 2026 C++ compiler. Press `F5` to build and start the game under the debugger. The game opens in a separate console so keyboard input works.

The VS Code settings in `.vscode/` use the Visual Studio installation on this computer. If Visual Studio is installed in a different location or version, update the paths in `tasks.json` and `c_cpp_properties.json`.
