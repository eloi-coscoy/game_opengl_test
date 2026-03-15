#pragma once

#include "elowaaahlib.h"
#include "input.h"
#include "render_interface.h"
#include "assets.h"
#include "sound.h"

//##################################################################################################
//                                       Game Consts
//##################################################################################################
constexpr  int UPDATE_PER_SECOND= 60;
constexpr double UPDATE_DELAY = 1/(float)UPDATE_PER_SECOND;
constexpr int WORLD_WIDTH = 320;
constexpr int WORLD_HEIGHT = 180;
constexpr int TILESIZE = 8;
constexpr IVec2 WORLD_GRID = {WORLD_WIDTH/TILESIZE,WORLD_HEIGHT/TILESIZE};


//##################################################################################################
//                                       Game Structs
//##################################################################################################
enum GameInputType
{
    MOVE_LEFT,
    MOVE_RIGHT,
    MOVE_UP,
    MOVE_DOWN,
    JUMP,

    MOUSE_LEFT,
    MOUSE_RIGHT,
    MOUSE_MIDDLE,

    GAME_INPUT_COUNT,
};

struct KeyMapping
{
    std::vector<KeyCodeID> keys;
};

struct Tile
{
    int neighbourMask;
    bool isVisible;
};

struct Player
{
    IVec2 pos;
    IVec2 prevPos;
    Vec2 speed;
    Vec2 solidSpeed;
    bool prevGrounded;
    bool grounded;
};

struct Solid
{
    const char* spriteID;
    IVec2 pos;
    IVec2 prevPos;
    Vec2 speed;
    Vec2 remainder;
    int keyframesIdx;
    std::vector<IVec2> keyframes;
};

struct GameState
{
    float updateTimer;
    bool initialized=false;
    Player player;
    std::vector<Solid> solids;

    std::array<IVec2,21> tileCoords;
    Tile worldGrid[WORLD_GRID.x][WORLD_GRID.y];
    KeyMapping KeyMapping[GAME_INPUT_COUNT];
};

//##################################################################################################
//                                       Game Globals
//##################################################################################################
extern GameState* gameState;


//##################################################################################################
//                                       Game Functions
//##################################################################################################

bool just_pressed(GameInputType type);

bool is_down(GameInputType type);
void set_volume(unsigned int volume);
//##################################################################################################
//                                       Game Functions (Exposed)
//##################################################################################################

extern "C"
{
    EXPORT_FN void update_game(GameState* gameStateIn, RenderData* renderDataIn, Input* inputIn, SoundState* soundStateIn, float dt);
}

