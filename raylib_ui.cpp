#include "raylib_ui.h"

#include "game.h"
#include "storage.h"

#define NOMINMAX
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

using namespace std;

namespace {

const int SCREEN_WIDTH = 1200;
const int SCREEN_HEIGHT = 780;
const int OUTPUT_WIDTH = 1920;
const int OUTPUT_HEIGHT = 1080;
const float UI_SCALE_X = static_cast<float>(OUTPUT_WIDTH) / SCREEN_WIDTH;
const float UI_SCALE_Y = static_cast<float>(OUTPUT_HEIGHT) / SCREEN_HEIGHT;
const float MOVE_REPEAT_INTERVAL = 0.17f;
const Color BACKGROUND = {18, 27, 28, 255};
const Color PANEL = {31, 43, 42, 255};
const Color PANEL_LIGHT = {48, 65, 60, 255};
const Color UI_TEXT = {243, 241, 229, 255};
const Color MUTED = {179, 194, 184, 255};
const Color ACCENT = {133, 202, 166, 255};
const Color UI_GOLD = {229, 190, 119, 255};
const Color UI_BORDER = {104, 127, 114, 255};

enum Screen { MENU, NAME_ENTRY, STARTER_PICK, WORLD, BATTLE, PARTY, SCORES };

struct GameState {
    Player player{};
    Map map{};
    Screen screen = MENU;
    bool hasGame = false;
    bool battleActive = false;
    bool messageVisible = false;
    bool shouldExit = false;
    int activePokemon = 0;
    int selectedStarter = -1;
    Pokemon wild{};
    string trainerName;
    string message;
    float messageTime = 0.0f;
    float walkTime = 0.0f;
    float moveRepeatTime = 0.0f;
    int heldMoveKey = 0;
    float playerAttackTime = 0.0f;
    float wildAttackTime = 0.0f;
    float effectivenessTime = 0.0f;
    double lastAttackEffectiveness = 1.0;
    string effectivenessText;
    Color effectivenessColor = UI_TEXT;
    float facing = 90.0f;
    float renderedFacing = 90.0f;
    int previousX = 1;
    int previousY = 1;
};

struct PartyCardLayout {
    Rectangle bounds{};
    bool large = false;
    int row = 0;
};

PartyCardLayout partyCardLayout(const GameState& state, int index) {
    int count = state.player.teamSize;
    if (count <= 1) return {{390, 145, 420, 500}, true, 0};
    if (count == 2) return {{185.0f + index * 430.0f, 145, 400, 500}, true, 0};
    if (count == 3) return {{65.0f + index * 365.0f, 145, 330, 500}, true, 0};

    int row = index / 3;
    int column = index % 3;
    int itemsOnRow = min(3, count - row * 3);
    float rowWidth = itemsOnRow * 330.0f + (itemsOnRow - 1) * 35.0f;
    float firstX = (SCREEN_WIDTH - rowWidth) * 0.5f;
    float x = firstX + column * 365.0f;
    float y = row == 0 ? 145.0f : 413.0f;
    return {{x, y, 330, 245}, false, row};
}

Font gameFont{};
bool customFont = false;
const int MODEL_COUNT = 6;
const int GRASS_TEXTURE_COUNT = 4;
const int PATH_TEXTURE_COUNT = 4;
const int WALL_TEXTURE_COUNT = 3;
Model pokemonModels[MODEL_COUNT]{};
ModelAnimation* pokemonAnimations[MODEL_COUNT]{};
int pokemonAnimationCounts[MODEL_COUNT]{};
Model trainerModel{};
ModelAnimation* trainerAnimations{};
int trainerAnimationCount = 0;
Shader characterShader{};
bool characterLightingLoaded = false;
Shader environmentShader{};
bool environmentShaderLoaded = false;
Mesh tilePlaneMesh{};
Mesh fieldPlaneMesh{};
Material grassMaterials[GRASS_TEXTURE_COUNT]{};
Material pathMaterials[PATH_TEXTURE_COUNT]{};
Material wallMaterials[WALL_TEXTURE_COUNT]{};
Material fieldMaterial{};
bool tileArtLoaded = false;
RenderTexture2D sceneTexture{};
RenderTexture2D interfaceTexture{};
RenderTexture2D characterOverlayTexture{};

void drawTile(float x, float y, float z, Material& material);
void drawTexturedField(float x, float y, float z);

const char* const MODEL_FILES[MODEL_COUNT] = {
    "eevee.glb", "charmander.glb", "squirtle.glb", "bulbasaur.glb",
    "pikachu.glb", "rattata.glb"
};

Vector2 logicalMousePosition() {
    Vector2 mouse = GetMousePosition();
    float scale = min(static_cast<float>(GetScreenWidth()) / OUTPUT_WIDTH,
                      static_cast<float>(GetScreenHeight()) / OUTPUT_HEIGHT);
    float offsetX = (GetScreenWidth() - OUTPUT_WIDTH * scale) * 0.5f;
    float offsetY = (GetScreenHeight() - OUTPUT_HEIGHT * scale) * 0.5f;
    return {(mouse.x - offsetX) / scale / UI_SCALE_X,
            (mouse.y - offsetY) / scale / UI_SCALE_Y};
}

void text(const string& value, float x, float y, float size, Color color = UI_TEXT) {
    DrawTextEx(gameFont, value.c_str(), {x, y}, size, 1.0f, color);
}

float textWidth(const string& value, float size) {
    return MeasureTextEx(gameFont, value.c_str(), size, 1.0f).x;
}

void drawRoundedBox(Rectangle bounds, Color fill, Color edge) {
    DrawRectangleRounded(bounds, 0.13f, 10, fill);
    DrawRectangleRoundedLinesEx(bounds, 0.13f, 10, 1.4f, edge);
}

bool button(Rectangle bounds, const string& label, bool enabled = true) {
    Vector2 mouse = logicalMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, bounds);
    Color fill = enabled ? (hovered ? Color{57, 93, 73, 255} : PANEL_LIGHT)
                         : Color{48, 57, 52, 255};
    DrawRectangleRec({bounds.x, bounds.y + 4, bounds.width, bounds.height},
                     Color{5, 17, 18, 115});
    drawRoundedBox(bounds, fill, hovered && enabled ? UI_GOLD : UI_BORDER);
    DrawRectangleRec({bounds.x + 6, bounds.y + 4, bounds.width - 12, 2},
                     enabled ? Color{159, 189, 143, 125}
                             : Color{100, 110, 97, 90});
    float size = 20.0f;
    float width = textWidth(label, size);
    text(label, bounds.x + (bounds.width - width) / 2.0f,
         bounds.y + (bounds.height - size) / 2.0f - 1.0f, size,
         enabled ? UI_TEXT : MUTED);
    return enabled && hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool menuAction(Rectangle bounds, const string& title, const string& hint,
                bool primary, bool enabled = true) {
    Vector2 mouse = logicalMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, bounds);
    bool active = enabled && hovered;
    Color fill = primary
        ? (active ? Color{242, 207, 139, 255} : Color{226, 187, 116, 255})
        : (active ? Color{58, 76, 69, 248} : Color{39, 54, 51, 238});
    Color edge = primary ? Color{255, 231, 183, 255}
                         : (active ? Color{144, 187, 157, 255}
                                   : Color{82, 105, 94, 255});
    Color titleColor = primary ? Color{34, 41, 36, 255} : UI_TEXT;
    Color hintColor = primary ? Color{78, 76, 59, 255} : MUTED;
    if (!enabled) {
        fill = Color{35, 44, 42, 220};
        edge = Color{59, 71, 66, 255};
        titleColor = Color{132, 145, 137, 255};
        hintColor = Color{111, 125, 117, 255};
    }

    DrawRectangleRounded({bounds.x, bounds.y + 4, bounds.width, bounds.height},
                         0.22f, 10, Color{5, 12, 14, 105});
    DrawRectangleRounded(bounds, 0.22f, 10, fill);
    DrawRectangleRoundedLinesEx(bounds, 0.22f, 10, active ? 2.0f : 1.1f, edge);
    float iconX = bounds.x + 30.0f;
    float iconY = bounds.y + bounds.height * 0.5f;
    DrawCircleV({iconX, iconY}, 15.0f,
                primary ? Color{191, 148, 79, 255} : Color{54, 76, 66, 255});
    if (primary) {
        DrawTriangle({iconX - 4.0f, iconY - 7.0f},
                     {iconX - 4.0f, iconY + 7.0f},
                     {iconX + 8.0f, iconY}, Color{255, 246, 222, 255});
    } else {
        DrawCircleLines(static_cast<int>(iconX), static_cast<int>(iconY), 5.0f,
                        enabled ? ACCENT : MUTED);
    }

    float titleSize = 18.0f;
    float hintSize = 11.0f;
    text(title, bounds.x + 59.0f, bounds.y + 12.0f, titleSize, titleColor);
    text(hint, bounds.x + 59.0f, bounds.y + 35.0f, hintSize, hintColor);
    text(active ? ">" : "+", bounds.x + bounds.width - 29.0f,
         bounds.y + 17.0f, 18.0f, enabled ? titleColor : hintColor);
    return active && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

Color typeColor(Type type) {
    switch (type) {
        case FIRE: return {238, 119, 72, 255};
        case WATER: return {84, 157, 226, 255};
        case GRASS: return {104, 190, 113, 255};
        case ELECTRIC: return {245, 203, 70, 255};
        default: return {203, 160, 112, 255};
    }
}

Color effectivenessFlash(double multiplier, Type attackType) {
    if (multiplier > 1.0) return Color{255, 225, 96, 255};
    if (multiplier < 1.0) return Color{157, 139, 227, 255};
    return typeColor(attackType);
}

void drawTypeIcon(float centerX, float centerY, Type type) {
    Color color = typeColor(type);
    drawRoundedBox({centerX - 13, centerY - 13, 26, 26}, color,
                 Color{35, 48, 37, 255});
    Color light = Color{247, 239, 211, 255};
    switch (type) {
        case FIRE:
            DrawRectangleRec({centerX - 3, centerY - 8, 6, 5}, light);
            DrawRectangleRec({centerX - 6, centerY - 3, 12, 6}, light);
            DrawRectangleRec({centerX - 4, centerY + 3, 8, 5}, light);
            DrawRectangleRec({centerX - 1, centerY - 1, 3, 8}, UI_GOLD);
            break;
        case WATER:
            DrawRectangleRec({centerX - 2, centerY - 8, 4, 5}, light);
            DrawRectangleRec({centerX - 5, centerY - 4, 10, 5}, light);
            DrawRectangleRec({centerX - 4, centerY + 1, 8, 5}, light);
            DrawRectangleRec({centerX - 2, centerY + 6, 4, 3}, light);
            break;
        case GRASS:
            DrawRectangleRec({centerX - 1, centerY - 2, 2, 10}, light);
            DrawRectangleRec({centerX - 7, centerY - 6, 6, 4}, light);
            DrawRectangleRec({centerX - 6, centerY - 2, 5, 3}, light);
            DrawRectangleRec({centerX + 1, centerY - 8, 6, 4}, light);
            DrawRectangleRec({centerX + 1, centerY - 4, 5, 3}, light);
            break;
        case ELECTRIC:
            DrawRectangleRec({centerX + 1, centerY - 9, 3, 6}, light);
            DrawRectangleRec({centerX - 2, centerY - 4, 7, 3}, light);
            DrawRectangleRec({centerX - 4, centerY - 1, 5, 3}, light);
            DrawRectangleRec({centerX - 1, centerY + 1, 3, 8}, light);
            break;
        default:
            DrawRectangleRec({centerX - 2, centerY - 8, 4, 16}, light);
            DrawRectangleRec({centerX - 8, centerY - 2, 16, 4}, light);
            DrawRectangleRec({centerX - 5, centerY - 5, 10, 10}, light);
            break;
    }
}

int pokemonIndex(const Pokemon& pokemon) {
    for (int i = 0; i < SPECIES_COUNT; i++) {
        if (pokemon.name == SPECIES[i].name) return i;
    }
    return 0;
}

const ModelAnimation* findAnimation(const ModelAnimation* animations, int count,
                                    const char* clip) {
    for (int i = 0; i < count; i++) {
        if (strcmp(animations[i].name, clip) == 0) return &animations[i];
    }
    return nullptr;
}

void drawPokemon3D(const Pokemon& pokemon, Vector3 base, float size,
                   const char* clip = "idle", float progress = -1.0f,
                   float rotation = 0.0f) {
    int index = pokemonIndex(pokemon);
    Model& model = pokemonModels[index];
    const ModelAnimation* animation = findAnimation(pokemonAnimations[index],
                                                     pokemonAnimationCounts[index], clip);
    if (animation != nullptr && animation->frameCount > 0) {
        int frame = progress >= 0.0f
                  ? static_cast<int>(min(1.0f, progress) * (animation->frameCount - 1))
                  : static_cast<int>(GetTime() * 24.0) % animation->frameCount;
        UpdateModelAnimation(model, *animation, frame);
    }
    DrawCircle3D({base.x, base.y + 0.025f, base.z}, 0.48f * size,
                 {1, 0, 0}, 90, Color{23, 41, 31, 125});
    DrawModelEx(model, base, {0, 1, 0}, rotation, {size, size, size}, WHITE);
}

void drawTrainer3D(Vector3 base, const char* clip = "idle",
                   float rotation = 0.0f) {
    const ModelAnimation* animation = findAnimation(trainerAnimations,
                                                      trainerAnimationCount, clip);
    if (animation != nullptr && animation->frameCount > 0) {
        int frame = static_cast<int>(GetTime() * 24.0) % animation->frameCount;
        UpdateModelAnimation(trainerModel, *animation, frame);
    }
    DrawCircle3D({base.x, base.y + 0.025f, base.z}, 0.34f,
                 {1, 0, 0}, 90, Color{23, 41, 31, 125});
    DrawModelEx(trainerModel, base, {0, 1, 0}, rotation, {1, 1, 1}, WHITE);
}

void drawTree(Vector3 base, float height, Color leaves) {
    Color trunk = {91, 69, 51, 255};
    Vector3 root = {base.x, base.y, base.z};
    Vector3 crownBase = {base.x, base.y + height * 0.56f, base.z};
    DrawCylinderEx(root, crownBase, 0.17f, 0.085f, 8, trunk);
    DrawCylinderEx({base.x, base.y + height * 0.30f, base.z},
                   {base.x - height * 0.24f, base.y + height * 0.66f,
                    base.z + height * 0.04f}, 0.075f, 0.035f, 7,
                   Color{104, 76, 52, 255});
    DrawCylinderEx({base.x + 0.02f, base.y + height * 0.39f, base.z},
                   {base.x + height * 0.22f, base.y + height * 0.69f,
                    base.z - height * 0.08f}, 0.07f, 0.03f, 7,
                   Color{104, 76, 52, 255});

    Color lightLeaf = {static_cast<unsigned char>(min(255, leaves.r + 18)),
                       static_cast<unsigned char>(min(255, leaves.g + 23)),
                       static_cast<unsigned char>(min(255, leaves.b + 12)), 255};
    Color deepLeaf = {static_cast<unsigned char>(max(0, leaves.r - 18)),
                      static_cast<unsigned char>(max(0, leaves.g - 20)),
                      static_cast<unsigned char>(max(0, leaves.b - 10)), 255};
    DrawSphere({base.x, base.y + height * 0.66f, base.z}, height * 0.25f, deepLeaf);
    DrawSphere({base.x - height * 0.15f, base.y + height * 0.61f,
                base.z + height * 0.05f}, height * 0.20f, leaves);
    DrawSphere({base.x + height * 0.16f, base.y + height * 0.64f,
                base.z + height * 0.06f}, height * 0.22f, lightLeaf);
    DrawSphere({base.x - height * 0.08f, base.y + height * 0.78f,
                base.z - height * 0.04f}, height * 0.20f, leaves);
    DrawSphere({base.x + height * 0.11f, base.y + height * 0.77f,
                base.z - height * 0.02f}, height * 0.17f, deepLeaf);
    for (int i = 0; i < 7; i++) {
        float angle = i * 2.39996f + base.x * 0.73f + base.z * 1.17f;
        float radius = height * (0.12f + 0.035f * (i % 3));
        float y = height * (0.59f + 0.055f * ((i * 3) % 4));
        float size = height * (0.105f + 0.012f * (i % 2));
        Color shade = (i % 3 == 0) ? lightLeaf : ((i % 3 == 1) ? leaves : deepLeaf);
        DrawSphere({base.x + cosf(angle) * radius,
                    base.y + y,
                    base.z + sinf(angle) * radius}, size, shade);
    }
}

unsigned int tileHash(int x, int y, int salt = 0) {
    unsigned int value = static_cast<unsigned int>(x * 374761393 + y * 668265263 + salt * 1442695041U);
    value = (value ^ (value >> 13)) * 1274126177U;
    return value ^ (value >> 16);
}

void drawFlower(Vector3 base, Color petal) {
    DrawCylinder({base.x, base.y + 0.07f, base.z}, 0.018f, 0.018f,
                 0.14f, 5, Color{72, 131, 72, 255});
    DrawSphere({base.x, base.y + 0.16f, base.z}, 0.055f, petal);
    DrawSphere({base.x, base.y + 0.16f, base.z}, 0.022f, UI_GOLD);
}

void drawRock(Vector3 base, float size, Color shade) {
    Color light = {static_cast<unsigned char>(min(255, shade.r + 17)),
                   static_cast<unsigned char>(min(255, shade.g + 17)),
                   static_cast<unsigned char>(min(255, shade.b + 14)), 255};
    Color shadow = {static_cast<unsigned char>(max(0, shade.r - 15)),
                    static_cast<unsigned char>(max(0, shade.g - 13)),
                    static_cast<unsigned char>(max(0, shade.b - 11)), 255};
    DrawSphere({base.x, base.y + size * 0.34f, base.z}, size * 0.48f, shadow);
    DrawSphere({base.x - size * 0.20f, base.y + size * 0.45f,
                base.z + size * 0.08f}, size * 0.36f, light);
    DrawSphere({base.x + size * 0.22f, base.y + size * 0.38f,
                base.z - size * 0.04f}, size * 0.34f, shade);
}

void drawGrassTuft(float x, float z, unsigned int seed) {
    Color colors[] = {{118, 166, 83, 255}, {143, 183, 91, 255},
                      {91, 146, 77, 255}, {171, 183, 105, 255}};
    for (int blade = 0; blade < 4; blade++) {
        float side = blade % 2 == 0 ? -1.0f : 1.0f;
        float front = blade < 2 ? -1.0f : 1.0f;
        Vector3 start = {x + side * 0.07f, 0.03f, z + front * 0.05f};
        Vector3 end = {start.x + side * (0.05f + blade * 0.007f),
                       0.28f + (seed % 5) * 0.035f,
                       start.z + front * 0.045f};
        DrawCylinderEx(start, end, 0.033f, 0.006f, 4, colors[(seed + blade) % 4]);
    }
}

Camera3D makeTiltedCamera(Vector3 target, float viewHeight) {
    Camera3D camera{};
    camera.position = {target.x, target.y + 20.0f, target.z + 12.0f};
    camera.target = target;
    camera.up = {0, 1, 0};
    float distance = sqrtf(20.0f * 20.0f + 12.0f * 12.0f);
    float horizontalView = viewHeight * SCREEN_WIDTH / SCREEN_HEIGHT;
    float fullHdViewHeight = horizontalView * OUTPUT_HEIGHT / OUTPUT_WIDTH;
    camera.fovy = 2.0f * atanf(fullHdViewHeight / (2.0f * distance)) * 57.29578f;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
}

void drawPanel(Rectangle bounds, Color color = PANEL) {
    DrawRectangleRounded({bounds.x + 1, bounds.y + 6, bounds.width, bounds.height},
                         0.08f, 8, Color{5, 12, 14, 105});
    drawRoundedBox(bounds, color, UI_BORDER);
    DrawRectangleRounded({bounds.x + 10, bounds.y + 5, bounds.width - 20, 2},
                         0.5f, 4, Color{199, 222, 208, 38});
}

void drawHeader(const string& title, const string& subtitle = "") {
    DrawCircle(49, 48, 15, Color{41, 79, 63, 255});
    DrawCircleLines(49, 48, 15, UI_GOLD);
    DrawCircle(49, 48, 5, ACCENT);
    text(title, 76, 30, 34, Color{8, 21, 20, 200});
    text(title, 73, 27, 34, UI_TEXT);
    if (!subtitle.empty()) text(subtitle, 44, 70, 17, MUTED);
    DrawLineEx({42, 103}, {SCREEN_WIDTH - 42.0f, 103}, 2.0f, UI_BORDER);
    DrawLineEx({46, 105}, {SCREEN_WIDTH - 46.0f, 105}, 1.0f,
               Color{133, 171, 126, 120});
}

void showMessage(GameState& state, const string& message) {
    state.message = message;
    state.messageVisible = true;
    state.messageTime = 3.4f;
}

void showAttackEffectiveness(GameState& state, const Pokemon& attacker,
                             const Pokemon& defender) {
    state.lastAttackEffectiveness = MULTIPLIER[attacker.type][defender.type];
    state.effectivenessTime = 2.0f;
    state.effectivenessColor = effectivenessFlash(state.lastAttackEffectiveness,
                                                   attacker.type);

    if (state.lastAttackEffectiveness > 1.0) {
        state.effectivenessText = "СУПЕРЭФФЕКТИВНО!  x2";
    } else if (state.lastAttackEffectiveness < 1.0) {
        state.effectivenessText = "Не очень эффективно...  x0.5";
    } else {
        state.effectivenessText = "Обычная эффективность";
    }
}

void drawEffectivenessNotice(const GameState& state) {
    if (state.effectivenessTime <= 0.0f || state.effectivenessText.empty()) return;

    float fade = min(1.0f, state.effectivenessTime / 0.35f);
    Color edge = state.effectivenessColor;
    edge.a = static_cast<unsigned char>(255.0f * fade);
    Rectangle box = {390, 111, 420, 34};
    drawRoundedBox(box, Color{15, 34, 30, 238}, edge);
    float width = textWidth(state.effectivenessText, 17);
    Color label = state.effectivenessColor;
    label.a = static_cast<unsigned char>(255.0f * fade);
    text(state.effectivenessText, box.x + (box.width - width) / 2.0f,
         box.y + 8.0f, 17, label);
}

void drawMessage(const GameState& state) {
    if (!state.messageVisible) return;
    Rectangle box = {280, 708, 640, 48};
    drawPanel(box, Color{22, 43, 38, 245});
    float width = textWidth(state.message, 18);
    text(state.message, box.x + (box.width - width) / 2, box.y + 13, 18, UI_GOLD);
}

void startNewGame(GameState& state) {
    state.player = Player{};
    state.map = Map{};
    state.trainerName.clear();
    state.hasGame = false;
    state.selectedStarter = -1;
    state.screen = NAME_ENTRY;
}

bool initializeWorld(GameState& state) {
    if (!initPlayer(state.player, state.trainerName)) return false;
    if (!createMap(state.map)) {
        freePlayer(state.player);
        return false;
    }
    generateMap(state.map);
    state.hasGame = true;
    state.activePokemon = 0;
    state.previousX = state.player.x;
    state.previousY = state.player.y;
    state.facing = 90.0f;
    state.renderedFacing = 90.0f;
    state.screen = WORLD;
    return true;
}

bool healPokemon(Player& player, int index) {
    if (player.potions <= 0 || index < 0 || index >= player.teamSize) return false;
    Pokemon& pokemon = player.team[index];
    if (pokemon.hp <= 0 || pokemon.hp == pokemon.maxHp) return false;
    player.potions--;
    pokemon.hp = min(pokemon.maxHp, pokemon.hp + 12);
    return true;
}

void eraseLastCharacter(string& value) {
    if (value.empty()) return;
    size_t start = value.size() - 1;
    while (start > 0 && (static_cast<unsigned char>(value[start]) & 0xC0) == 0x80) {
        start--;
    }
    value.erase(start);
}

void startBattle(GameState& state) {
    int speciesIndex = rand() % SPECIES_COUNT;
    int level = state.player.depth + rand() % 3 - 1;
    if (level < 1) level = 1;
    state.wild = createPokemon(speciesIndex, level);
    state.activePokemon = firstAlive(state.player);
    state.battleActive = true;
    state.screen = BATTLE;
    state.effectivenessTime = 0.0f;
    state.effectivenessText.clear();
    showMessage(state, "Появился дикий " + state.wild.name + "!");
}

void finishBattle(GameState& state, const string& message) {
    state.battleActive = false;
    state.screen = WORLD;
    showMessage(state, message);
}

void endRun(GameState& state) {
    appendScore(state.player);
    remove("save.txt");
    freePlayer(state.player);
    freeMap(state.map);
    state.hasGame = false;
    state.battleActive = false;
    state.screen = MENU;
    showMessage(state, "Команда проиграла. Результат добавлен в рекорды.");
}

void enemyTurn(GameState& state) {
    state.wildAttackTime = 0.72f;
    int damage = calcDamage(state.wild, state.player.team[state.activePokemon]);
    Pokemon& defender = state.player.team[state.activePokemon];
    defender.hp -= damage;
    if (defender.hp < 0) defender.hp = 0;
    string result = state.wild.name + " атакует: -" + to_string(damage) + " HP";
    if (defender.hp == 0) {
        state.activePokemon = firstAlive(state.player);
        if (state.activePokemon < 0) {
            showMessage(state, "Вся команда потеряла сознание!");
            endRun(state);
            return;
        }
        result += ". На бой выходит " + state.player.team[state.activePokemon].name;
    }
    showMessage(state, result);
}

void playerAttack(GameState& state) {
    state.playerAttackTime = 0.72f;
    Pokemon& attacker = state.player.team[state.activePokemon];
    showAttackEffectiveness(state, attacker, state.wild);
    int damage = calcDamage(attacker, state.wild);
    state.wild.hp -= damage;
    if (state.wild.hp < 0) state.wild.hp = 0;
    if (state.wild.hp == 0) {
        int experience = state.wild.level * 8;
        int levels = gainExp(attacker, experience);
        string effectiveness = state.lastAttackEffectiveness > 1.0
            ? "Суперэффективно! " : (state.lastAttackEffectiveness < 1.0
                ? "Не очень эффективно. " : "");
        finishBattle(state, effectiveness + "Победа! Опыт +" + to_string(experience) +
                            (levels ? ", новый уровень!" : ""));
        return;
    }
    showMessage(state, attacker.name + " наносит " + to_string(damage) + " урона.");
    enemyTurn(state);
}

void throwBall(GameState& state) {
    if (state.player.pokeballs <= 0) {
        showMessage(state, "Покеболы закончились.");
        return;
    }
    state.player.pokeballs--;
    int missing = state.wild.maxHp - state.wild.hp;
    int chance = 25 + missing * 65 / state.wild.maxHp;
    if (chance > 90) chance = 90;
    if (rand() % 100 < chance) {
        if (addToTeam(state.player, state.wild)) {
            state.player.caught++;
            finishBattle(state, "Покебол сработал! " + state.wild.name + " в команде.");
        } else {
            finishBattle(state, "Команда заполнена. Дикий покемон убежал.");
        }
        return;
    }
    showMessage(state, state.wild.name + " вырвался из покебола!");
    enemyTurn(state);
}

void useBattlePotion(GameState& state) {
    if (!healPokemon(state.player, state.activePokemon)) {
        showMessage(state, state.player.potions <= 0 ? "Зелий больше нет." : "Здоровье уже полное.");
        return;
    }
    showMessage(state, state.player.team[state.activePokemon].name + " восстановил здоровье.");
    enemyTurn(state);
}

void fleeBattle(GameState& state) {
    if (rand() % 100 < 50) finishBattle(state, "Удалось убежать от покемона.");
    else {
        showMessage(state, "Побег не удался!");
        enemyTurn(state);
    }
}

void changePokemon(GameState& state, int index) {
    if (index < 0 || index >= state.player.teamSize || index == state.activePokemon ||
        state.player.team[index].hp <= 0) return;
    state.activePokemon = index;
    showMessage(state, state.player.team[index].name + " выходит на бой.");
    enemyTurn(state);
}

void nextFloor(GameState& state) {
    state.player.depth++;
    state.player.x = 1;
    state.player.y = 1;
    state.previousX = 1;
    state.previousY = 1;
    state.facing = 90.0f;
    state.renderedFacing = 90.0f;
    state.walkTime = 0.0f;
    for (int i = 0; i < state.player.teamSize; i++) {
        Pokemon& pokemon = state.player.team[i];
        if (pokemon.hp > 0) pokemon.hp = min(pokemon.maxHp, pokemon.hp + 3);
    }
    generateMap(state.map);
    showMessage(state, "Вы спустились на этаж " + to_string(state.player.depth) + ".");
}

void movePlayer(GameState& state, int dx, int dy) {
    int x = state.player.x + dx;
    int y = state.player.y + dy;
    if (state.map.cells[y][x] == WALL) return;
    state.facing = atan2f(static_cast<float>(dx), static_cast<float>(dy)) * 57.2957795f;
    state.previousX = state.player.x;
    state.previousY = state.player.y;
    state.player.x = x;
    state.player.y = y;
    state.walkTime = 0.18f;
    state.player.steps++;
    char cell = state.map.cells[y][x];
    if (cell == ITEM) {
        if (rand() % 2 == 0) {
            state.player.potions++;
            showMessage(state, "Найдено зелье!");
        } else {
            state.player.pokeballs += 2;
            showMessage(state, "Найдены два покебола!");
        }
        state.map.cells[y][x] = FLOOR;
    } else if (cell == EXIT_CELL) {
        nextFloor(state);
    } else if (cell == GRASS_CELL && rand() % 100 < 25) {
        startBattle(state);
    }
}

void drawHealthBar(float x, float y, float width, int hp, int maxHp) {
    float ratio = maxHp > 0 ? static_cast<float>(hp) / maxHp : 0;
    ratio = max(0.0f, min(1.0f, ratio));
    DrawRectangleRounded({x, y + 2, width, 15}, 0.45f, 8,
                         Color{9, 20, 20, 235});
    DrawRectangleRoundedLinesEx({x, y + 2, width, 15}, 0.45f, 8, 1.0f,
                                Color{92, 111, 100, 255});
    Color color = ratio > 0.5f ? Color{107, 207, 159, 255}
                : ratio > 0.25f ? Color{248, 196, 99, 255}
                                : Color{229, 106, 91, 255};
    float fillWidth = (width - 4.0f) * ratio;
    if (fillWidth > 1.0f) {
        Rectangle fill = {x + 2, y + 4, fillWidth, 11};
        DrawRectangleRounded(fill, 0.45f, 8, color);
        DrawRectangleRounded({fill.x + 2, fill.y + 1, max(0.0f, fill.width - 4), 2},
                             0.5f, 4, Color{255, 255, 255, 48});
    }
}

void drawWorld3D(const GameState& state) {
    float progress = 1.0f - min(1.0f, state.walkTime / 0.18f);
    float fromX = static_cast<float>(state.previousX);
    float fromZ = static_cast<float>(state.previousY);
    float playerX = fromX + (state.player.x - fromX) * progress;
    float playerZ = fromZ + (state.player.y - fromZ) * progress;
    Vector3 target = {playerX, 0.2f, playerZ};
    BeginMode3D(makeTiltedCamera(target, 13.0f));
    drawTexturedField((state.map.width - 1) * 0.5f, -0.28f,
                   (state.map.height - 1) * 0.5f);

    for (int y = 0; y < state.map.height; y++) {
        for (int x = 0; x < state.map.width; x++) {
            float wx = static_cast<float>(x);
            float wz = static_cast<float>(y);
            char cell = state.map.cells[y][x];
            unsigned int seed = tileHash(x, y, state.player.depth);
            if (cell == WALL) {
                Color stone = {static_cast<unsigned char>(83 + seed % 20),
                               static_cast<unsigned char>(89 + (seed >> 4) % 18),
                               static_cast<unsigned char>(74 + (seed >> 8) % 14), 255};
                DrawCube({wx, 0.37f, wz}, 0.98f, 0.78f, 0.98f, stone);
                DrawCube({wx - 0.18f, 0.83f, wz + 0.04f}, 0.60f, 0.22f,
                         0.74f, Color{108, 108, 83, 255});
                DrawCube({wx + 0.19f, 0.81f, wz - 0.04f}, 0.55f, 0.18f,
                         0.63f, Color{95, 102, 79, 255});
                if ((seed % 3) == 0) {
                    DrawCube({wx, 0.96f, wz}, 0.18f, 0.09f, 0.19f,
                             Color{112, 145, 85, 255});
                }
                if ((x + y) % 3 == 0) {
                    drawTree({wx, 0.86f, wz}, 2.45f + (seed % 5) * 0.10f,
                             Color{47, 106, 69, 255});
                }
                drawTile(wx, 0.95f, wz, wallMaterials[seed % WALL_TEXTURE_COUNT]);
            } else if (cell == GRASS_CELL) {
                drawTile(wx, -0.015f, wz, grassMaterials[seed % GRASS_TEXTURE_COUNT]);
                drawGrassTuft(wx - 0.20f, wz - 0.17f, seed);
                drawGrassTuft(wx + 0.20f, wz + 0.17f, seed >> 3);
                if (seed % 7 == 0) {
                    drawFlower({wx + 0.18f, 0.02f, wz - 0.20f},
                               Color{236, 139, 111, 255});
                } else if (seed % 11 == 0) {
                    drawRock({wx - 0.17f, 0.0f, wz + 0.18f}, 0.25f,
                             Color{115, 122, 91, 255});
                }
            } else if (cell == FLOOR) {
                drawTile(wx, -0.015f, wz, pathMaterials[seed % PATH_TEXTURE_COUNT]);
            } else if (cell == ITEM) {
                drawTile(wx, -0.015f, wz, pathMaterials[seed % PATH_TEXTURE_COUNT]);
                DrawCircle3D({wx, 0.015f, wz}, 0.42f, {1, 0, 0}, 90,
                             Color{248, 196, 99, 175});
                DrawSphere({wx, 0.37f, wz}, 0.22f, Color{233, 83, 78, 255});
                DrawCylinder({wx, 0.27f, wz}, 0.22f, 0.22f, 0.09f, 14,
                             Color{247, 239, 211, 255});
                DrawSphere({wx, 0.29f, wz}, 0.075f, Color{40, 59, 52, 255});
                DrawSphere({wx, 0.30f, wz}, 0.042f, Color{247, 239, 211, 255});
            } else if (cell == EXIT_CELL) {
                float pulse = 0.05f * sinf(static_cast<float>(GetTime() * 2.4));
                drawTile(wx, -0.015f, wz, pathMaterials[seed % PATH_TEXTURE_COUNT]);
                DrawCube({wx, 0.025f, wz}, 1.25f, 0.13f, 1.20f,
                         Color{124, 112, 82, 255});
                DrawCube({wx - 0.52f, 0.67f, wz}, 0.20f, 1.32f, 0.24f,
                         Color{203, 169, 99, 255});
                DrawCube({wx + 0.52f, 0.67f, wz}, 0.20f, 1.32f, 0.24f,
                         Color{203, 169, 99, 255});
                DrawCube({wx, 1.37f, wz}, 1.24f, 0.22f, 0.28f,
                         Color{229, 194, 119, 255});
                DrawCube({wx, 1.27f, wz}, 0.72f, 0.08f, 0.20f,
                         Color{122, 93, 62, 255});
                DrawCube({wx, 0.70f + pulse, wz - 0.03f}, 0.70f, 1.08f, 0.08f,
                         Color{123, 92, 182, 230});
                DrawSphere({wx, 1.76f + pulse, wz}, 0.12f, UI_GOLD);
            }
        }
    }

    drawTrainer3D({playerX, 0.0f, playerZ}, state.walkTime > 0 ? "walk" : "idle",
                  state.renderedFacing);
    if (state.player.teamSize > 0) {
        float angle = state.renderedFacing * 0.0174532925f;
        float companionX = playerX + 0.72f * cosf(angle) - 0.42f * sinf(angle);
        float companionZ = playerZ - 0.72f * sinf(angle) - 0.42f * cosf(angle);
        drawPokemon3D(state.player.team[max(0, firstAlive(state.player))],
                      {companionX, 0.0f, companionZ}, 0.55f,
                      state.walkTime > 0 ? "walk" : "idle", -1.0f,
                      state.renderedFacing);
    }
    EndMode3D();
}

void drawMountainRidge(float z, float baseY, float height, Color color, int offset) {
    for (int i = 0; i < 8; i++) {
        float left = -14.0f + i * 3.8f;
        float peak = left + 1.6f + ((i + offset) % 3) * 0.35f;
        float right = left + 4.1f;
        float backZ = z - height * (0.72f + ((i + offset) % 4) * 0.09f);
        DrawTriangle3D({left, baseY, z}, {peak, baseY, backZ},
                       {right, baseY, z}, color);
        DrawTriangle3D({peak, baseY + 0.01f, backZ}, {right, baseY + 0.01f, z},
                       {right, baseY + 0.01f, z - 0.7f},
                       Color{static_cast<unsigned char>(max(0, color.r - 10)),
                             static_cast<unsigned char>(max(0, color.g - 8)),
                             static_cast<unsigned char>(max(0, color.b - 4)), 255});
    }
}

void drawCombatBurst(float x, float z, Color color, float progress) {
    if (progress < 0.18f || progress > 0.88f) return;
    float time = static_cast<float>(GetTime() * 4.0);
    for (int i = 0; i < 7; i++) {
        float angle = time + i * 6.2831853f / 7.0f;
        float radius = 0.34f + progress * 0.80f;
        float px = x + cosf(angle) * radius;
        float pz = z + sinf(angle) * radius * 0.55f;
        float py = 0.72f + 0.32f * sinf(angle * 2.0f + time);
        float size = (i % 3 == 0) ? 0.13f : 0.085f;
        DrawSphere({px, py, pz}, size * 0.62f, color);
        DrawSphere({px - 0.02f, py + size * 0.36f, pz}, size * 0.20f,
                   Color{255, 247, 225, 220});
    }
}

void drawBattle3D(const GameState& state) {
    DrawRectangleGradientV(0, 0, OUTPUT_WIDTH, OUTPUT_HEIGHT,
                           Color{139, 174, 178, 255}, Color{176, 190, 160, 255});
    BeginMode3D(makeTiltedCamera({0.0f, 0.8f, 0.0f}, 13.0f));

    drawMountainRidge(-4.3f, -0.08f, 3.0f, Color{102, 126, 119, 255}, 0);
    drawMountainRidge(-3.9f, -0.06f, 2.4f, Color{80, 108, 99, 255}, 2);

    drawTexturedField(0, -0.26f, 0);

    for (int i = 0; i < 11; i++) {
        float x = -11.0f + i * 2.2f + sinf(i * 1.73f) * 0.48f;
        float z = -5.3f + (i % 3) * 0.62f;
        float height = 2.2f + ((i * 7) % 4) * 0.30f;
        Color canopy = (i % 2 == 0) ? Color{52, 94, 65, 255}
                                     : Color{62, 105, 72, 255};
        drawTree({x, -0.12f, z}, height, canopy);
    }
    for (int i = 0; i < 8; i++) {
        float side = (i % 2 == 0) ? -1.0f : 1.0f;
        float x = side * (6.2f + (i % 4) * 1.1f);
        float z = -1.5f + (i / 2) * 1.2f;
        if (i % 3 == 0) {
            drawFlower({x, -0.10f, z}, Color{222, 181, 133, 255});
        } else {
            drawGrassTuft(x, z, tileHash(i * 13, i * 29, 4));
        }
        if (i % 2 == 0) {
            drawRock({x + side * 0.35f, -0.12f, z + 0.24f}, 0.32f,
                     Color{109, 113, 96, 255});
        }
    }

    Vector3 playerPad = {-3.65f, 0.03f, -1.5f};
    Vector3 wildPad = {3.55f, 0.03f, -1.5f};

    if (state.player.teamSize > 0 && state.activePokemon >= 0) {
        bool attacking = state.playerAttackTime > 0;
        float progress = 1.0f - min(1.0f, state.playerAttackTime / 0.72f);
        float lunge = attacking ? sinf(progress * 3.1415926f) * 0.78f : 0.0f;
        drawPokemon3D(state.player.team[state.activePokemon],
                      {playerPad.x + lunge, playerPad.y, playerPad.z}, 1.46f,
                      attacking ? "attack" : "idle", progress, 28.0f);
        if (attacking) {
            const Pokemon& attacker = state.player.team[state.activePokemon];
            double multiplier = MULTIPLIER[attacker.type][state.wild.type];
            drawCombatBurst(wildPad.x - 0.70f, wildPad.z,
                            effectivenessFlash(multiplier, attacker.type), progress);
        }
    }

    bool wildAttacking = state.wildAttackTime > 0;
    float wildProgress = 1.0f - min(1.0f, state.wildAttackTime / 0.72f);
    float wildLunge = wildAttacking ? sinf(wildProgress * 3.1415926f) * 0.72f : 0.0f;
    drawPokemon3D(state.wild,
                  {wildPad.x - wildLunge, wildPad.y, wildPad.z}, 1.50f,
                  wildAttacking ? "attack" : "idle", wildProgress, -28.0f);
    if (wildAttacking) {
        const Pokemon& defender = state.player.team[state.activePokemon];
        double multiplier = MULTIPLIER[state.wild.type][defender.type];
        drawCombatBurst(playerPad.x + 0.70f, playerPad.z,
                        effectivenessFlash(multiplier, state.wild.type), wildProgress);
    }
    EndMode3D();
}

void drawGallery3D(const GameState& state) {
    bool starters = state.screen == STARTER_PICK;
    bool party = state.screen == PARTY;
    float viewHeight = 13.0f;
    BeginMode3D(makeTiltedCamera({0.0f, 0.85f, 0.0f}, viewHeight));
    drawTexturedField(0, -0.22f, 0);
    for (int z = 2; z <= 6; z++) {
        for (int x = -1; x <= 1; x++) {
            drawTile(static_cast<float>(x), -0.13f, static_cast<float>(z),
                     pathMaterials[(x + z + PATH_TEXTURE_COUNT) % PATH_TEXTURE_COUNT]);
        }
    }
    for (int i = -6; i <= 6; i++) {
        drawTree({static_cast<float>(i) * 2.4f, -0.08f, -6.6f},
                 2.25f + ((i + 12) % 4) * 0.26f,
                 (i % 2 == 0) ? Color{47, 106, 69, 255}
                              : Color{59, 124, 77, 255});
        if (i % 2 == 0) {
            drawFlower({static_cast<float>(i) * 1.8f, -0.08f, 5.3f},
                       Color{246, 191, 105, 255});
        }
    }

    if (!starters && !party) {
        int index = (static_cast<int>(GetTime() / 4) % 4) + 1;
        Pokemon pokemon = createPokemon(index, 5);
        DrawCircle3D({3.8f, 0.0f, 0.0f}, 1.75f, {1, 0, 0}, 90,
                     Color{52, 90, 63, 255});
        DrawCircle3D({3.8f, 0.025f, 0.0f}, 1.55f, {1, 0, 0}, 90,
                     Color{172, 173, 108, 255});
        drawPokemon3D(pokemon, {3.8f, 0.05f, 0.0f}, 2.05f);
        drawTrainer3D({0.5f, 0.0f, 1.8f});
    }
    EndMode3D();
}

void drawScreen3D(const GameState& state) {
    if (state.screen == WORLD) drawWorld3D(state);
    else if (state.screen == BATTLE) drawBattle3D(state);
    else drawGallery3D(state);
}

void renderCharacterOverlay(const GameState& state) {
    BeginTextureMode(characterOverlayTexture);
    ClearBackground(Color{0, 0, 0, 0});
    if (state.screen != STARTER_PICK && state.screen != PARTY &&
        state.screen != BATTLE) {
        EndTextureMode();
        return;
    }
    Vector3 cameraTarget = state.screen == BATTLE ? Vector3{0.0f, 0.8f, 0.0f}
                                                  : Vector3{0.0f, 0.85f, 0.0f};
    BeginMode3D(makeTiltedCamera(cameraTarget, 13.0f));

    if (state.screen == STARTER_PICK) {
        const int species[] = {0, 1, 2, 3};
        const float centers[] = {195.0f, 465.0f, 735.0f, 1005.0f};
        for (int i = 0; i < 4; i++) {
            float x = (centers[i] - SCREEN_WIDTH * 0.5f) / 60.0f;
            Pokemon pokemon = createPokemon(species[i], 1);
            drawPokemon3D(pokemon, {x, 0.05f, -0.55f}, 1.58f);
        }
    } else if (state.screen == PARTY) {
        for (int i = 0; i < state.player.teamSize; i++) {
            PartyCardLayout layout = partyCardLayout(state, i);
            float centerX = layout.bounds.x + layout.bounds.width * 0.5f;
            float x = (centerX - SCREEN_WIDTH * 0.5f) / 60.0f;
            float z = layout.large ? -0.55f : (layout.row == 0 ? -2.8f : -0.10f);
            float size = layout.large
                ? (state.player.teamSize == 1 ? 2.38f
                   : state.player.teamSize == 2 ? 2.16f : 1.86f)
                : 1.10f;
            drawPokemon3D(state.player.team[i], {x, 0.05f, z}, size);
        }
    } else if (state.player.teamSize > 0) {
        int activeIndex = max(0, min(state.activePokemon, state.player.teamSize - 1));
        Vector3 playerPad = {-3.65f, 0.05f, -1.5f};
        Vector3 wildPad = {3.55f, 0.05f, -1.5f};

        bool attacking = state.playerAttackTime > 0.0f;
        float progress = 1.0f - min(1.0f, state.playerAttackTime / 0.72f);
        float lunge = attacking ? sinf(progress * 3.1415926f) * 0.78f : 0.0f;
        drawPokemon3D(state.player.team[activeIndex],
                      {playerPad.x + lunge, playerPad.y, playerPad.z}, 1.46f,
                      attacking ? "attack" : "idle", progress, 28.0f);
        if (attacking) {
            const Pokemon& attacker = state.player.team[activeIndex];
            double multiplier = MULTIPLIER[attacker.type][state.wild.type];
            drawCombatBurst(wildPad.x - 0.70f, wildPad.z,
                            effectivenessFlash(multiplier, attacker.type), progress);
        }

        bool wildAttacking = state.wildAttackTime > 0.0f;
        float wildProgress = 1.0f - min(1.0f, state.wildAttackTime / 0.72f);
        float wildLunge = wildAttacking
                        ? sinf(wildProgress * 3.1415926f) * 0.72f : 0.0f;
        drawPokemon3D(state.wild,
                      {wildPad.x - wildLunge, wildPad.y, wildPad.z}, 1.50f,
                      wildAttacking ? "attack" : "idle", wildProgress, -28.0f);
        if (wildAttacking) {
            const Pokemon& defender = state.player.team[activeIndex];
            double multiplier = MULTIPLIER[state.wild.type][defender.type];
            drawCombatBurst(playerPad.x + lunge + 0.70f, playerPad.z,
                            effectivenessFlash(multiplier, state.wild.type), wildProgress);
        }
    }

    EndMode3D();
    EndTextureMode();
}

void compositeCharacterOverlay(const GameState& state) {
    if (state.screen != STARTER_PICK && state.screen != PARTY &&
        state.screen != BATTLE) return;
    DrawTexturePro(characterOverlayTexture.texture,
                   {0, 0, static_cast<float>(characterOverlayTexture.texture.width),
                    -static_cast<float>(characterOverlayTexture.texture.height)},
                   {0, 0, static_cast<float>(OUTPUT_WIDTH),
                    static_cast<float>(OUTPUT_HEIGHT)},
                   {0, 0}, 0, WHITE);
}

string modelPath(const char* fileName) {
    string fromProject = string("assets/models/") + fileName;
    if (FileExists(fromProject.c_str())) return fromProject;
    return string("../../assets/models/") + fileName;
}

string texturePath(const char* fileName) {
    string fromProject = string("assets/textures/") + fileName;
    if (FileExists(fromProject.c_str())) return fromProject;
    return string("../../assets/textures/") + fileName;
}

void loadEnvironmentShader() {
    const char* vertexShader = R"GLSL(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
out vec2 fragTexCoord;
out vec4 fragColor;
out vec3 fragNormal;
void main() {
    vec4 worldPosition = matModel * vec4(vertexPosition, 1.0);
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    fragNormal = normalize(mat3(matNormal) * vertexNormal);
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";
    const char* fragmentShader = R"GLSL(
#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
in vec3 fragNormal;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
void main() {
    vec4 albedo = texture(texture0, fragTexCoord) * colDiffuse * fragColor;
    vec3 normal = normalize(fragNormal);
    vec3 lightDirection = normalize(vec3(-0.45, 0.84, 0.38));
    float diffuse = max(dot(normal, lightDirection), 0.0);
    float skyFill = max(normal.y, 0.0) * 0.13;
    float ambient = 0.38 + skyFill;
    vec3 lit = albedo.rgb * (ambient + diffuse * 0.62);
    finalColor = vec4(lit, albedo.a);
}
)GLSL";
    environmentShader = LoadShaderFromMemory(vertexShader, fragmentShader);
    environmentShaderLoaded = IsShaderValid(environmentShader);
}

Material loadNaturalMaterial(const char* fileName) {
    Material material = LoadMaterialDefault();
    Texture2D texture = LoadTexture(texturePath(fileName).c_str());
    if (texture.id > 0) {
        GenTextureMipmaps(&texture);
        SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
        SetTextureWrap(texture, TEXTURE_WRAP_REPEAT);
        SetMaterialTexture(&material, MATERIAL_MAP_DIFFUSE, texture);
    }
    if (environmentShaderLoaded) material.shader = environmentShader;
    return material;
}

void loadTileArt() {
    loadEnvironmentShader();
    const char* grassFiles[GRASS_TEXTURE_COUNT] = {
        "grass_real_0.png", "grass_real_1.png", "grass_real_2.png", "grass_real_3.png"
    };
    const char* pathFiles[PATH_TEXTURE_COUNT] = {
        "path_real_0.png", "path_real_1.png", "path_real_2.png", "path_real_3.png"
    };
    const char* wallFiles[WALL_TEXTURE_COUNT] = {
        "wall_real_0.png", "wall_real_1.png", "wall_real_2.png"
    };

    for (int i = 0; i < GRASS_TEXTURE_COUNT; i++) {
        grassMaterials[i] = loadNaturalMaterial(grassFiles[i]);
    }
    for (int i = 0; i < PATH_TEXTURE_COUNT; i++) {
        pathMaterials[i] = loadNaturalMaterial(pathFiles[i]);
    }
    for (int i = 0; i < WALL_TEXTURE_COUNT; i++) {
        wallMaterials[i] = loadNaturalMaterial(wallFiles[i]);
    }
    fieldMaterial = loadNaturalMaterial("arena_real.png");

    tilePlaneMesh = GenMeshPlane(0.96f, 0.96f, 1, 1);
    fieldPlaneMesh = GenMeshPlane(100.0f, 100.0f, 1, 1);
    for (int i = 0; i < fieldPlaneMesh.vertexCount; i++) {
        fieldPlaneMesh.texcoords[2 * i] *= 100.0f;
        fieldPlaneMesh.texcoords[2 * i + 1] *= 100.0f;
    }
    UpdateMeshBuffer(fieldPlaneMesh, RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD,
                     fieldPlaneMesh.texcoords,
                     fieldPlaneMesh.vertexCount * 2 * sizeof(float), 0);
    tileArtLoaded = tilePlaneMesh.vboId != nullptr && fieldPlaneMesh.vboId != nullptr;
}

void drawTile(float x, float y, float z, Material& material) {
    if (tileArtLoaded) {
        DrawMesh(tilePlaneMesh, material, MatrixTranslate(x, y, z));
    } else {
        DrawCube({x, y - 0.04f, z}, 0.96f, 0.08f, 0.96f, Color{75, 111, 77, 255});
    }
}

void drawTexturedField(float x, float y, float z) {
    if (tileArtLoaded) {
        DrawMesh(fieldPlaneMesh, fieldMaterial, MatrixTranslate(x, y, z));
    } else {
        DrawPlane({x, y, z}, {100, 100}, Color{54, 82, 62, 255});
    }
}

void unloadTileArt() {
    if (tilePlaneMesh.vboId != nullptr) UnloadMesh(tilePlaneMesh);
    if (fieldPlaneMesh.vboId != nullptr) UnloadMesh(fieldPlaneMesh);
    for (Material& material : grassMaterials) {
        if (material.maps != nullptr) UnloadMaterial(material);
    }
    for (Material& material : pathMaterials) {
        if (material.maps != nullptr) UnloadMaterial(material);
    }
    for (Material& material : wallMaterials) {
        if (material.maps != nullptr) UnloadMaterial(material);
    }
    if (fieldMaterial.maps != nullptr) UnloadMaterial(fieldMaterial);
    if (environmentShaderLoaded) UnloadShader(environmentShader);
}

void applyCharacterShader(Model& model) {
    if (!characterLightingLoaded) return;
    for (int material = 0; material < model.materialCount; material++) {
        model.materials[material].shader = characterShader;
    }
}

void loadCharacterModels() {
    const char* vertexShader = R"GLSL(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;
in vec4 vertexBoneIds;
in vec4 vertexBoneWeights;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
uniform mat4 boneMatrices[64];
out vec2 fragTexCoord;
out vec4 fragColor;
out vec3 fragNormal;
void main() {
    vec4 weights = vertexBoneWeights;
    mat4 skin = mat4(1.0);
    if (dot(weights, vec4(1.0)) > 0.001) {
        skin = boneMatrices[int(vertexBoneIds.x + 0.5)] * weights.x
             + boneMatrices[int(vertexBoneIds.y + 0.5)] * weights.y
             + boneMatrices[int(vertexBoneIds.z + 0.5)] * weights.z
             + boneMatrices[int(vertexBoneIds.w + 0.5)] * weights.w;
    }
    vec4 localPosition = skin * vec4(vertexPosition, 1.0);
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    fragNormal = normalize(mat3(matNormal) * mat3(skin) * vertexNormal);
    gl_Position = mvp * localPosition;
}
)GLSL";

    const char* fragmentShader = R"GLSL(
#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
in vec3 fragNormal;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
void main() {
    vec4 base = texture(texture0, fragTexCoord) * colDiffuse * fragColor;
    vec3 normal = normalize(fragNormal);
    vec3 lightDirection = normalize(vec3(-0.48, 0.82, 0.50));
    vec3 viewDirection = normalize(vec3(0.0, 0.58, 1.0));
    float diffuse = max(dot(normal, lightDirection), 0.0);
    float wrappedDiffuse = max((dot(normal, lightDirection) + 0.22) / 1.22, 0.0);
    float specular = pow(max(dot(normal, normalize(lightDirection + viewDirection)), 0.0), 30.0);
    float rim = pow(1.0 - max(dot(normal, viewDirection), 0.0), 3.0);
    vec3 ambientLight = vec3(0.34, 0.39, 0.34);
    vec3 warmKeyLight = vec3(1.0, 0.91, 0.77) * (0.48 * wrappedDiffuse);
    vec3 coolSkyLight = vec3(0.31, 0.43, 0.48) * max(normal.y, 0.0) * 0.13;
    vec3 lit = base.rgb * (ambientLight + warmKeyLight + coolSkyLight);
    lit += vec3(1.0, 0.88, 0.70) * specular * (0.08 + diffuse * 0.10);
    lit += base.rgb * vec3(0.10, 0.15, 0.12) * rim * 0.10;
    finalColor = vec4(lit, base.a);
}
)GLSL";

    characterShader = LoadShaderFromMemory(vertexShader, fragmentShader);
    characterLightingLoaded = IsShaderValid(characterShader);

    for (int i = 0; i < SPECIES_COUNT; i++) {
        string path = modelPath(MODEL_FILES[i]);
        pokemonModels[i] = LoadModel(path.c_str());
        applyCharacterShader(pokemonModels[i]);
        pokemonAnimations[i] = LoadModelAnimations(path.c_str(), &pokemonAnimationCounts[i]);
    }
    string trainerPath = modelPath("trainer.glb");
    trainerModel = LoadModel(trainerPath.c_str());
    applyCharacterShader(trainerModel);
    trainerAnimations = LoadModelAnimations(trainerPath.c_str(), &trainerAnimationCount);
}

void unloadCharacterModels() {
    for (int i = 0; i < SPECIES_COUNT; i++) {
        if (pokemonAnimationCounts[i] > 0) {
            UnloadModelAnimations(pokemonAnimations[i], pokemonAnimationCounts[i]);
        }
        if (pokemonModels[i].meshCount > 0) UnloadModel(pokemonModels[i]);
    }
    if (trainerAnimationCount > 0) {
        UnloadModelAnimations(trainerAnimations, trainerAnimationCount);
    }
    if (trainerModel.meshCount > 0) UnloadModel(trainerModel);
    if (characterLightingLoaded) UnloadShader(characterShader);
}

void drawMenu(GameState& state) {
    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT,
                           Color{8, 17, 18, 174}, Color{10, 19, 18, 28});

    DrawCircle(76, 65, 24, Color{29, 49, 42, 245});
    DrawCircleLines(76, 65, 24, Color{220, 184, 116, 255});
    DrawCircle(76, 65, 7, ACCENT);
    DrawCircleLines(76, 65, 13, Color{190, 211, 186, 190});
    text("ПОКЕ-РОГАЛИК", 115, 38, 31, UI_TEXT);
    text("ПРИКЛЮЧЕНИЕ НАЧИНАЕТСЯ С ТЕБЯ", 118, 79, 12, MUTED);
    string worldNote = "НОВЫЙ МАРШРУТ  •  НОВАЯ КОМАНДА";
    float worldNoteWidth = textWidth(worldNote, 12);
    text(worldNote, SCREEN_WIDTH - 58.0f - worldNoteWidth, 59, 12,
         Color{210, 221, 202, 220});
    DrawLineEx({58, 119}, {SCREEN_WIDTH - 58.0f, 119}, 1.0f,
               Color{210, 222, 205, 72});

    drawPanel({55, 151, 490, 567}, Color{18, 29, 30, 238});
    text("ТВОЁ ПРИКЛЮЧЕНИЕ", 91, 183, 12, ACCENT);
    text("Впереди — целый мир", 91, 216, 27, UI_TEXT);
    text("Исследуй этажи, находи союзников", 91, 257, 15, MUTED);
    text("и становись сильнее с каждым боем.", 91, 280, 15, MUTED);
    DrawLineEx({91, 315}, {509, 315}, 1.0f, Color{190, 210, 191, 55});

    if (menuAction({88, 335, 424, 62}, "Начать новое приключение",
                   "Создать героя и выбрать первого покемона", true)) {
        startNewGame(state);
    }
    bool canContinue = FileExists("save.txt");
    if (menuAction({88, 406, 424, 62}, "Продолжить путь",
                   canContinue ? "Вернуться к сохранённому забегу"
                               : "Сохранение пока не найдено",
                   false, canContinue)) {
        if (loadGame(state.player, state.map)) {
            state.hasGame = true;
            state.activePokemon = max(0, firstAlive(state.player));
            state.previousX = state.player.x;
            state.previousY = state.player.y;
            state.screen = WORLD;
        } else showMessage(state, "Сохранение отсутствует или повреждено.");
    }
    if (menuAction({88, 477, 424, 62}, "Таблица рекордов",
                   "Посмотреть результаты тренеров", false)) {
        state.screen = SCORES;
    }
    if (menuAction({88, 548, 424, 62}, "Выйти из игры",
                   "Завершить приключение", false)) {
        state.shouldExit = true;
    }
    DrawCircle(99, 657, 3, UI_GOLD);
    text("WASD", 113, 648, 12, UI_TEXT);
    text("исследование", 159, 648, 12, MUTED);
    DrawCircle(270, 657, 3, UI_GOLD);
    text("1–5", 284, 648, 12, UI_TEXT);
    text("команды в бою", 316, 648, 12, MUTED);

    int previewIndex = (static_cast<int>(GetTime() / 4) % 4) + 1;
    Pokemon display = createPokemon(previewIndex, 5);
    Rectangle companionCard = {730, 581, 397, 100};
    DrawRectangleRounded(companionCard, 0.18f, 12, Color{20, 33, 33, 221});
    DrawRectangleRoundedLinesEx(companionCard, 0.18f, 12, 1.2f,
                                Color{205, 220, 199, 100});
    DrawCircle(759, 613, 5, typeColor(display.type));
    text("ТВОЙ ВОЗМОЖНЫЙ НАПАРНИК", 774, 602, 11, MUTED);
    text(display.name, 756, 628, 22, UI_TEXT);
    float typeWidth = textWidth(typeName(display.type), 13);
    DrawRectangleRounded({1056 - typeWidth - 20, 634, typeWidth + 18, 25},
                         0.45f, 8, Color{43, 61, 52, 244});
    text(typeName(display.type), 1045 - typeWidth, 639, 13,
         typeColor(display.type));
}

void drawNameEntry(GameState& state) {
    drawHeader("НОВОЕ ПРИКЛЮЧЕНИЕ", "Как зовут тренера?");
    drawPanel({300, 225, 600, 300}, Color{25, 43, 38, 225});
    text("Введи имя", 355, 270, 24);
    drawRoundedBox({355, 320, 490, 58}, Color{15, 31, 29, 255}, ACCENT);
    string shown = state.trainerName + ((static_cast<int>(GetTime() * 2) % 2) ? "|" : "");
    text(shown, 375, 337, 21, UI_TEXT);
    text("Enter — продолжить     Backspace — удалить", 355, 410, 16, MUTED);
    if (button({355, 450, 225, 52}, "Назад")) state.screen = MENU;
    if (button({620, 450, 225, 52}, "Далее", !state.trainerName.empty())) {
        state.selectedStarter = -1;
        state.screen = STARTER_PICK;
    }
}

void drawStarterPickBackground(GameState& state) {
    drawHeader("ВЫБЕРИ СТАРТОВОГО ПОКЕМОНА", "Это будет твой первый напарник, " + state.trainerName + "!");
    const float cardWidth = 250;
    for (int i = 0; i < 4; i++) {
        float x = 70.0f + static_cast<float>(i) * 270.0f;
        Rectangle card = {x, 165, cardWidth, 445};
        bool selected = state.selectedStarter == i;
        drawPanel(card, selected ? Color{38, 65, 52, 248}
                                 : Color{22, 34, 32, 246});
        if (selected) DrawRectangleLinesEx(card, 3.0f, ACCENT);
    }
}

void drawStarterPickForeground(GameState& state) {
    const int species[] = {0, 1, 2, 3};
    const float cardWidth = 250;
    for (int i = 0; i < 4; i++) {
        float x = 70.0f + static_cast<float>(i) * 270.0f;
        bool selected = state.selectedStarter == i;
        Pokemon pokemon = createPokemon(species[i], 1);
        float nameWidth = textWidth(pokemon.name, 23);
        text(pokemon.name, x + (cardWidth - nameWidth) / 2, 425, 23);
        string type = typeName(pokemon.type);
        float typeWidth = textWidth(type, 17);
        text(type, x + (cardWidth - typeWidth) / 2, 462, 17, typeColor(pokemon.type));
        text("Здоровье " + to_string(pokemon.maxHp), x + 36, 510, 16, MUTED);
        if (button({x + 25, 548, 200, 45}, selected ? "Выбран" : "Выбрать")) {
            state.selectedStarter = i;
        }
    }
    if (button({450, 655, 300, 55}, "Начать путешествие", state.selectedStarter >= 0)) {
        if (initializeWorld(state)) {
            addToTeam(state.player, createPokemon(species[state.selectedStarter], 1));
            showMessage(state, "В путь, " + state.trainerName + "!");
        } else showMessage(state, "Не удалось подготовить игру.");
    }
}

void drawStarterPick(GameState& state) {
    drawStarterPickBackground(state);
    drawStarterPickForeground(state);
}

void drawMiniMap(const Map& map, int playerX, int playerY) {
    Rectangle frame = {56, 128, 206, 126};
    drawPanel(frame, Color{20, 39, 35, 229});
    text("КАРТА ЭТАЖА", 72, 140, 15, UI_GOLD);
    const float cell = 7.0f;
    float left = 73.0f;
    float top = 164.0f;
    for (int y = 0; y < map.height; y++) {
        for (int x = 0; x < map.width; x++) {
            Color color = map.cells[y][x] == WALL ? Color{56, 74, 61, 255}
                        : map.cells[y][x] == GRASS_CELL ? Color{114, 154, 83, 255}
                        : map.cells[y][x] == ITEM ? Color{231, 112, 84, 255}
                        : map.cells[y][x] == EXIT_CELL ? UI_GOLD
                        : Color{171, 156, 112, 255};
            int px = static_cast<int>(left + x * cell);
            int py = static_cast<int>(top + y * cell);
            DrawRectangle(px, py, 6, 6, color);
        }
    }
    int playerCellX = static_cast<int>(left + playerX * cell);
    int playerCellY = static_cast<int>(top + playerY * cell);
    DrawRectangle(playerCellX - 1, playerCellY - 1, 8, 8, UI_TEXT);
    DrawRectangle(playerCellX, playerCellY, 6, 6, Color{207, 87, 67, 255});
}

void drawWorld(GameState& state) {
    drawHeader("ЭТАЖ " + to_string(state.player.depth), "Тренер " + state.player.name + " • найди выход на следующий этаж");
    drawMiniMap(state.map, state.player.x, state.player.y);
    drawPanel({56, 274, 206, 132}, Color{24, 39, 36, 235});
    DrawCircle(82, 306, 12, Color{51, 78, 62, 255});
    DrawCircleLines(82, 306, 12, UI_GOLD);
    DrawCircle(82, 306, 4, ACCENT);
    text("ЦЕЛЬ ЭТАЖА", 104, 294, 13, UI_GOLD);
    text("Найди светлую", 76, 329, 16, UI_TEXT);
    text("арку в лесу", 76, 353, 16, UI_TEXT);

    bool compactRoster = state.player.teamSize > 4;
    float rosterHeight = compactRoster ? 425.0f : 355.0f;
    drawPanel({770, 145, 355, rosterHeight}, Color{24, 38, 36, 243});
    text("КОМАНДА", 795, 166, 22, UI_GOLD);
    text(to_string(state.player.teamSize) + "/" + to_string(MAX_TEAM) + " покемонов",
         795, 197, 14, MUTED);
    for (int i = 0; i < state.player.teamSize; i++) {
        const Pokemon& pokemon = state.player.team[i];
        float y = (compactRoster ? 207.0f : 225.0f) +
                  static_cast<float>(i) * (compactRoster ? 47.0f : 58.0f);
        float rowHeight = compactRoster ? 42.0f : 52.0f;
        bool active = i == state.activePokemon;
        DrawRectangleRounded({788, y - 5, 319, rowHeight}, 0.14f, 8,
                             active ? Color{47, 68, 57, 245}
                                    : Color{27, 42, 39, 205});
        if (active) {
            DrawRectangleRounded({788, y - 5, 3, rowHeight}, 0.5f, 4, ACCENT);
        }
        drawTypeIcon(815, y + (compactRoster ? 9.0f : 12.0f), pokemon.type);
        text(pokemon.name, 838, y - 1, 15, pokemon.hp > 0 ? UI_TEXT : MUTED);
        text("Ур. " + to_string(pokemon.level), 1040, y, 12, MUTED);
        drawHealthBar(838, y + (compactRoster ? 18.0f : 24.0f), 185,
                      pokemon.hp, pokemon.maxHp);
        text(to_string(pokemon.hp) + "/" + to_string(pokemon.maxHp),
             1032, y + (compactRoster ? 17.0f : 23.0f), 10, MUTED);
    }
    float suppliesLineY = compactRoster ? 488.0f : 459.0f;
    DrawLineEx({795, suppliesLineY}, {1100, suppliesLineY}, 1.0f,
               Color{147, 171, 151, 92});
    text("Покеболы", 795, suppliesLineY + 19.0f, 13, MUTED);
    text(to_string(state.player.pokeballs), 870, suppliesLineY + 17.0f, 16, UI_TEXT);
    text("Зелья", 963, suppliesLineY + 19.0f, 13, MUTED);
    text(to_string(state.player.potions), 1010, suppliesLineY + 17.0f, 16, UI_TEXT);

    float controlsY = compactRoster ? 579.0f : 515.0f;
    drawPanel({770, controlsY, 355, 115}, Color{22, 36, 34, 245});
    text("УПРАВЛЕНИЕ", 793, controlsY + 11.0f, 12, UI_GOLD);
    DrawRectangleRounded({792, controlsY + 34.0f, 63, 24}, 0.3f, 6,
                         Color{50, 67, 59, 255});
    text("WASD", 802, controlsY + 39.0f, 12, UI_TEXT);
    text("или стрелки — движение", 866, controlsY + 39.0f, 13, MUTED);
    DrawRectangleRounded({792, controlsY + 63.0f, 22, 22}, 0.3f, 6,
                         Color{50, 67, 59, 255});
    text("T", 799, controlsY + 66.0f, 12, UI_TEXT);
    text("команда", 821, controlsY + 66.0f, 12, MUTED);
    DrawRectangleRounded({900, controlsY + 63.0f, 22, 22}, 0.3f, 6,
                         Color{50, 67, 59, 255});
    text("P", 907, controlsY + 66.0f, 12, UI_TEXT);
    text("зелье", 929, controlsY + 66.0f, 12, MUTED);
    text("Esc — сохранить и вернуться", 793, controlsY + 91.0f, 12, MUTED);
    if (state.messageVisible && state.messageTime > 0) drawMessage(state);
}

void drawBattle(GameState& state) {
    drawHeader("ДИКАЯ ВСТРЕЧА", "Победи покемона или поймай его в покебол");
    drawEffectivenessNotice(state);
    Pokemon& active = state.player.team[state.activePokemon];

    drawPanel({55, 155, 410, 98}, Color{25, 38, 37, 235});
    drawTypeIcon(430, 185, active.type);
    text(active.name + "   Ур. " + to_string(active.level), 82, 171, 20);
    drawHealthBar(82, 209, 344, active.hp, active.maxHp);
    text(to_string(active.hp) + " / " + to_string(active.maxHp) + " HP",
         315, 225, 13, MUTED);

    drawPanel({735, 155, 410, 98}, Color{25, 38, 37, 235});
    drawTypeIcon(1110, 185, state.wild.type);
    text(state.wild.name + "   Ур. " + to_string(state.wild.level), 762, 171, 20);
    drawHealthBar(762, 209, 344, state.wild.hp, state.wild.maxHp);
    text(to_string(state.wild.hp) + " / " + to_string(state.wild.maxHp) + " HP",
         995, 225, 13, MUTED);

    drawPanel({55, 600, 1090, 148});
    text("Твой ход", 82, 618, 18, UI_GOLD);
    const string actions[] = {"Атака [1]", "Покебол [2]", "Зелье [3]", "Смена [4]", "Бежать [5]"};
    for (int i = 0; i < 5; i++) {
        Rectangle b = {80.0f + i * 212, 655, 192, 55};
        if (button(b, actions[i])) {
            if (i == 0) playerAttack(state);
            if (i == 1) throwBall(state);
            if (i == 2) useBattlePotion(state);
            if (i == 3) state.screen = PARTY;
            if (i == 4) fleeBattle(state);
        }
    }
    drawMessage(state);
}

void drawPartyBackground(GameState& state) {
    drawHeader(state.battleActive ? "ВЫБЕРИ ПОКЕМОНА" : "ТВОЯ КОМАНДА",
               "Выбери напарника для исследования или боя");
    for (int i = 0; i < state.player.teamSize; i++) {
        Rectangle card = partyCardLayout(state, i).bounds;
        drawPanel(card, i == state.activePokemon ? Color{31, 51, 44, 248}
                                                 : Color{21, 33, 32, 246});
        if (i == state.activePokemon) DrawRectangleRoundedLinesEx(card, 0.035f,
                                                                  8, 2.2f, ACCENT);
    }
}

void drawPartyForeground(GameState& state) {
    for (int i = 0; i < state.player.teamSize; i++) {
        PartyCardLayout layout = partyCardLayout(state, i);
        Rectangle card = layout.bounds;
        float x = card.x;
        float y = card.y;
        const Pokemon& pokemon = state.player.team[i];
        bool active = i == state.activePokemon;
        Rectangle numberBadge = {x + card.width - 92.0f, y + 17.0f, 72.0f, 38.0f};
        DrawRectangleRounded(numberBadge, 0.20f, 8, Color{41, 58, 51, 248});
        DrawRectangleRoundedLinesEx(numberBadge, 0.20f, 8, 1.0f,
                                    Color{112, 145, 124, 220});
        string number = to_string(i + 1);
        text(number, numberBadge.x + (numberBadge.width - textWidth(number, 16)) * 0.5f,
             numberBadge.y + 9.0f, 16, UI_TEXT);

        if (layout.large) {
            text(active ? "ТВОЙ НАПАРНИК" : "ПОКЕМОН КОМАНДЫ",
                 x + 26.0f, y + 292.0f, 11, active ? ACCENT : MUTED);
            text(pokemon.name, x + 26.0f, y + 313.0f, 25, UI_TEXT);
            drawTypeIcon(x + card.width - 40.0f, y + 346.0f, pokemon.type);
            text(typeName(pokemon.type) + "  •  Ур. " + to_string(pokemon.level),
                 x + 27.0f, y + 347.0f, 15, typeColor(pokemon.type));
            text("ЗДОРОВЬЕ", x + 27.0f, y + 379.0f, 11, MUTED);
            string hpText = to_string(pokemon.hp) + " / " + to_string(pokemon.maxHp);
            float hpWidth = textWidth(hpText, 12);
            text(hpText, x + card.width - hpWidth - 27.0f, y + 378.0f, 12, MUTED);
            drawHealthBar(x + 27.0f, y + 398.0f, card.width - 54.0f,
                          pokemon.hp, pokemon.maxHp);

            string actionLabel = pokemon.hp <= 0 ? "Выбыл"
                : active ? (state.battleActive ? "Уже в бою" : "Активный покемон")
                         : (state.battleActive ? "Выбрать для боя" : "Выбрать активным");
            bool actionClicked = button({x + 27.0f, y + 430.0f,
                                         card.width - 54.0f, 46.0f},
                                        actionLabel, pokemon.hp > 0 && !active);
            Vector2 mouse = logicalMousePosition();
            bool cardClicked = CheckCollisionPointRec(mouse, card) &&
                               IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
            if (actionClicked || cardClicked) {
                if (state.battleActive) {
                    if (pokemon.hp > 0 && !active) {
                        changePokemon(state, i);
                        if (state.screen != MENU) state.screen = BATTLE;
                    }
                } else if (pokemon.hp > 0) {
                    state.activePokemon = i;
                }
            }
            continue;
        }

        text(pokemon.name, x + 24.0f, y + 148.0f, 20,
             pokemon.hp > 0 ? UI_TEXT : MUTED);
        drawTypeIcon(x + card.width - 36.0f, y + 163.0f, pokemon.type);
        text(typeName(pokemon.type) + "  •  Ур. " + to_string(pokemon.level),
             x + 24.0f, y + 178.0f, 14, typeColor(pokemon.type));
        text(to_string(pokemon.hp) + " / " + to_string(pokemon.maxHp) + " HP",
             x + 24.0f, y + 199.0f, 11, MUTED);
        drawHealthBar(x + 24.0f, y + 216.0f, card.width - 48.0f,
                      pokemon.hp, pokemon.maxHp);
        bool selectedCard = CheckCollisionPointRec(logicalMousePosition(), card) &&
                            IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (selectedCard) {
            if (state.battleActive) {
                if (pokemon.hp > 0 && !active) {
                    changePokemon(state, i);
                    if (state.screen != MENU) state.screen = BATTLE;
                }
            } else if (pokemon.hp > 0) state.activePokemon = i;
        }
    }
    if (button({430, 680, 340, 48},
               state.battleActive ? "Вернуться в бой" : "Продолжить исследование")) {
        state.screen = state.battleActive ? BATTLE : WORLD;
    }
}

void drawParty(GameState& state) {
    drawPartyBackground(state);
    drawPartyForeground(state);
}

void drawScores() {
    drawHeader("ТАБЛИЦА РЕКОРДОВ", "Лучшие забеги тренеров");
    drawPanel({200, 135, 800, 530}, Color{24, 43, 37, 220});
    ifstream input("scores.txt");
    string line;
    float y = 175;
    int count = 0;
    while (input && getline(input, line) && count < 18) {
        text(to_string(count + 1) + ".", 245, y, 20, UI_GOLD);
        text(line, 290, y, 18, UI_TEXT);
        y += 27;
        count++;
    }
    if (count == 0) text("Здесь пока пусто. Время начать первый забег!", 280, 210, 19, MUTED);
}

void updateInput(GameState& state) {
    float frameTime = GetFrameTime();
    float angleDelta = fmodf(state.facing - state.renderedFacing + 540.0f, 360.0f) - 180.0f;
    state.renderedFacing += angleDelta * min(1.0f, frameTime * 14.0f);
    if (state.renderedFacing < 0.0f) state.renderedFacing += 360.0f;
    if (state.renderedFacing >= 360.0f) state.renderedFacing -= 360.0f;
    if (state.messageTime > 0) state.messageTime -= frameTime;
    else state.messageVisible = false;
    state.walkTime = max(0.0f, state.walkTime - frameTime);
    state.moveRepeatTime = max(0.0f, state.moveRepeatTime - frameTime);
    state.playerAttackTime = max(0.0f, state.playerAttackTime - frameTime);
    state.wildAttackTime = max(0.0f, state.wildAttackTime - frameTime);
    state.effectivenessTime = max(0.0f, state.effectivenessTime - frameTime);
    if (state.screen != WORLD) {
        state.heldMoveKey = 0;
        state.moveRepeatTime = 0.0f;
    }

    if (state.screen == MENU && IsKeyPressed(KEY_ESCAPE)) state.shouldExit = true;
    if (state.screen == NAME_ENTRY) {
        int key = GetCharPressed();
        while (key > 0) {
            if (key >= 32 && state.trainerName.size() < 54) {
                if (key < 0x80) state.trainerName += static_cast<char>(key);
                else if (key < 0x800) {
                    state.trainerName += static_cast<char>(0xC0 | (key >> 6));
                    state.trainerName += static_cast<char>(0x80 | (key & 0x3F));
                } else {
                    state.trainerName += static_cast<char>(0xE0 | (key >> 12));
                    state.trainerName += static_cast<char>(0x80 | ((key >> 6) & 0x3F));
                    state.trainerName += static_cast<char>(0x80 | (key & 0x3F));
                }
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE)) eraseLastCharacter(state.trainerName);
        if (IsKeyPressed(KEY_ENTER) && !state.trainerName.empty()) state.screen = STARTER_PICK;
        if (IsKeyPressed(KEY_ESCAPE)) state.screen = MENU;
    } else if (state.screen == STARTER_PICK) {
        for (int i = 0; i < 4; i++) if (IsKeyPressed(KEY_ONE + i)) state.selectedStarter = i;
        if (IsKeyPressed(KEY_ESCAPE)) state.screen = NAME_ENTRY;
    } else if (state.screen == WORLD) {
        if (IsKeyPressed(KEY_ESCAPE)) {
            saveGame(state.player, state.map);
            state.screen = MENU;
            state.hasGame = false;
            freePlayer(state.player);
            freeMap(state.map);
        } else if (IsKeyPressed(KEY_T)) state.screen = PARTY;
        else if (IsKeyPressed(KEY_P)) {
            int alive = firstAlive(state.player);
            if (alive >= 0 && healPokemon(state.player, alive)) showMessage(state, "Использовано зелье.");
            else showMessage(state, "Сейчас нельзя использовать зелье.");
        } else {
            int moveKey = 0;
            int dx = 0;
            int dy = 0;
            if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) {
                moveKey = KEY_W;
                dy = -1;
            } else if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) {
                moveKey = KEY_S;
                dy = 1;
            } else if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
                moveKey = KEY_A;
                dx = -1;
            } else if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
                moveKey = KEY_D;
                dx = 1;
            }

            if (moveKey != state.heldMoveKey) {
                state.heldMoveKey = moveKey;
                state.moveRepeatTime = 0.0f;
            }
            if (moveKey == 0) {
                state.moveRepeatTime = 0.0f;
            } else if (state.moveRepeatTime <= 0.0f) {
                movePlayer(state, dx, dy);
                state.moveRepeatTime = MOVE_REPEAT_INTERVAL;
            }
        }
    } else if (state.screen == PARTY) {
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_T)) state.screen = state.battleActive ? BATTLE : WORLD;
        for (int i = 0; i < state.player.teamSize; i++) {
            if (IsKeyPressed(KEY_ONE + i)) {
                if (state.battleActive) {
                    changePokemon(state, i);
                    if (state.screen != MENU) state.screen = BATTLE;
                } else state.activePokemon = i;
            }
        }
    } else if (state.screen == BATTLE) {
        if (IsKeyPressed(KEY_ONE)) playerAttack(state);
        else if (IsKeyPressed(KEY_TWO)) throwBall(state);
        else if (IsKeyPressed(KEY_THREE)) useBattlePotion(state);
        else if (IsKeyPressed(KEY_FOUR)) state.screen = PARTY;
        else if (IsKeyPressed(KEY_FIVE)) fleeBattle(state);
    } else if (state.screen == SCORES && IsKeyPressed(KEY_ESCAPE)) state.screen = MENU;
}

void drawCurrentScreen(GameState& state) {
    switch (state.screen) {
        case MENU: drawMenu(state); break;
        case NAME_ENTRY: drawNameEntry(state); break;
        case STARTER_PICK: drawStarterPick(state); break;
        case WORLD: drawWorld(state); break;
        case BATTLE: drawBattle(state); break;
        case PARTY: drawParty(state); break;
        case SCORES:
            drawScores();
            if (button({460, 700, 280, 50}, "Назад")) state.screen = MENU;
            break;
    }
}

} // namespace

int runRaylibGame() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(OUTPUT_WIDTH, OUTPUT_HEIGHT, "Поке-рогалик — Raylib");
    SetWindowMinSize(1280, 720);
    SetTargetFPS(60);
    sceneTexture = LoadRenderTexture(OUTPUT_WIDTH, OUTPUT_HEIGHT);
    interfaceTexture = LoadRenderTexture(OUTPUT_WIDTH, OUTPUT_HEIGHT);
    characterOverlayTexture = LoadRenderTexture(OUTPUT_WIDTH, OUTPUT_HEIGHT);
    SetTextureFilter(sceneTexture.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(interfaceTexture.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(characterOverlayTexture.texture, TEXTURE_FILTER_BILINEAR);
    loadTileArt();
    loadCharacterModels();

    const char* fontPaths[] = {
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/tahoma.ttf"
    };
    int codepoints[200];
    int count = 0;
    for (int c = 32; c <= 126; c++) codepoints[count++] = c;
    for (int c = 0x400; c <= 0x45F; c++) codepoints[count++] = c;
    codepoints[count++] = 0x2022;
    codepoints[count++] = 0x2013;
    codepoints[count++] = 0x2014;
    for (const char* path : fontPaths) {
        if (FileExists(path)) {
            gameFont = LoadFontEx(path, 48, codepoints, count);
            customFont = gameFont.texture.id != 0;
            if (customFont) break;
        }
    }
    if (!customFont) gameFont = GetFontDefault();

    GameState state;
    while (!WindowShouldClose() && !state.shouldExit) {
        updateInput(state);
        BeginDrawing();
        ClearBackground(BACKGROUND);
        BeginTextureMode(sceneTexture);
        ClearBackground(Color{137, 188, 193, 255});
        drawScreen3D(state);
        EndTextureMode();
        renderCharacterOverlay(state);

        BeginTextureMode(interfaceTexture);
        ClearBackground(BACKGROUND);
        DrawTexturePro(sceneTexture.texture,
                       {0, 0, static_cast<float>(sceneTexture.texture.width),
                        -static_cast<float>(sceneTexture.texture.height)},
                       {0, 0, static_cast<float>(OUTPUT_WIDTH),
                        static_cast<float>(OUTPUT_HEIGHT)}, {0, 0}, 0, WHITE);
        if (state.screen == STARTER_PICK) {
            rlPushMatrix();
            rlScalef(UI_SCALE_X, UI_SCALE_Y, 1.0f);
            drawStarterPickBackground(state);
            rlPopMatrix();

            compositeCharacterOverlay(state);

            rlPushMatrix();
            rlScalef(UI_SCALE_X, UI_SCALE_Y, 1.0f);
            drawStarterPickForeground(state);
            rlPopMatrix();
        } else if (state.screen == PARTY) {
            rlPushMatrix();
            rlScalef(UI_SCALE_X, UI_SCALE_Y, 1.0f);
            drawPartyBackground(state);
            rlPopMatrix();

            compositeCharacterOverlay(state);

            rlPushMatrix();
            rlScalef(UI_SCALE_X, UI_SCALE_Y, 1.0f);
            drawPartyForeground(state);
            rlPopMatrix();
        } else {
            compositeCharacterOverlay(state);
            rlPushMatrix();
            rlScalef(UI_SCALE_X, UI_SCALE_Y, 1.0f);
            drawCurrentScreen(state);
            rlPopMatrix();
        }
        EndTextureMode();

        float scale = min(static_cast<float>(GetScreenWidth()) / OUTPUT_WIDTH,
                          static_cast<float>(GetScreenHeight()) / OUTPUT_HEIGHT);
        float width = OUTPUT_WIDTH * scale;
        float height = OUTPUT_HEIGHT * scale;
        float x = (GetScreenWidth() - width) * 0.5f;
        float y = (GetScreenHeight() - height) * 0.5f;
        DrawTexturePro(interfaceTexture.texture,
                       {0, 0, static_cast<float>(interfaceTexture.texture.width),
                        -static_cast<float>(interfaceTexture.texture.height)},
                       {x, y, width, height}, {0, 0}, 0, WHITE);
        EndDrawing();
    }

    if (state.hasGame) {
        saveGame(state.player, state.map);
        freePlayer(state.player);
        freeMap(state.map);
    }
    if (customFont) UnloadFont(gameFont);
    unloadCharacterModels();
    unloadTileArt();
    UnloadRenderTexture(sceneTexture);
    UnloadRenderTexture(interfaceTexture);
    UnloadRenderTexture(characterOverlayTexture);
    CloseWindow();
    return 0;
}
