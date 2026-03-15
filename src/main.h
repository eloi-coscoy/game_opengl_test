#pragma once
#include "elowaaahlib.h"
#include "game.h"
#include "input.h"
#include "sound.h"


static KeyCodeID KeyCodeLookupTable[KEY_COUNT];


//##################################################################################################
//                                       Game DLL Stuff
//##################################################################################################
// This is the function pointer to update_game in game.cpp
typedef decltype(update_game) update_game_type;

//##################################################################################################
//                                       Cross Platform functions
//##################################################################################################

void reload_game_dll(BumpAllocator* transientStorage);

void update_game(GameState* gameStateIn, RenderData* renderDataIn, Input* inputIn,SoundState* soundStateIn, float dt);

void reload_game_dll(BumpAllocator* transientStorage);
