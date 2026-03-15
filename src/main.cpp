#include "main.h"

#include "platform.h"
#include "gl_renderer.h"


GameState* gameState;

//##################################################################################################
//                                       Game DLL Stuff
//##################################################################################################
static update_game_type* update_game_ptr;
//##################################################################################################
//                                       Cross Platform functions
//##################################################################################################


int main(){
    //Initialize timestamp
    get_delta_time();

    BumpAllocator transientStorage=make_bump_allocator(MB(50));
    BumpAllocator persistentStorage=make_bump_allocator(MB(256));

    input =(Input*)bump_alloc(&persistentStorage, sizeof(Input));
    if(!input)
    {
        SM_ERROR("Failed to allocate Input");
        return -1;
    }
    renderData = (RenderData*)bump_alloc(&persistentStorage, sizeof(RenderData));
    if(!renderData)
    {
        SM_ERROR("Failed to allocate RenderData");
        return -1;
    }
    gameState = (GameState*)bump_alloc(&persistentStorage, sizeof(GameState));
    if(!gameState)
    {
        SM_ERROR("Failed to allocate GameState");
        return -1;
    }
    soundState = (SoundState*)bump_alloc(&persistentStorage, sizeof(SoundState));
    if(!soundState)
    {
        SM_ERROR("Failed to allocate SoundState");
        return -1;
    }
    soundState->transientStorage= &transientStorage;
    soundState->allocatedsoundsBuffer= bump_alloc(&persistentStorage, SOUNDS_BUFFER_SIZE);
    if(!soundState->allocatedsoundsBuffer)
    {
        SM_ERROR("Failed to allocated Sounds buffer");
        return -1;
    }


    platform_fill_keycode_lookup_table();
    platform_create_window(1280,720,"Elowaah's Engine");
    platform_set_vsync(true);
    if(!platform_init_audio())
    {
        SM_ERROR("Failed to initialize Audio");
        return -1;
    }

    gl_init(&transientStorage);

    while(running){
        float dt= get_delta_time();
        reload_game_dll(&transientStorage);

        platform_update_window();
        update_game(gameState,renderData,input,soundState,dt);
        gl_render(&transientStorage);
        platform_update_audio(dt);

        platform_swap_buffers();
        transientStorage.used=0;
    }
    return 0;
}

void update_game(GameState* gameStateIn, RenderData* renderDataIn, Input* inputIn,SoundState* soundStateIn , float dt)
{
    update_game_ptr(gameStateIn, renderDataIn,  inputIn,soundStateIn, dt);
}

void reload_game_dll(BumpAllocator* transientStorage)
{
    static void* gameDLL;
    static long long lastEditTimestampGameDLL;

    long long currentTimestampGameDLL= get_timestamp("game.dll");
    if(currentTimestampGameDLL>lastEditTimestampGameDLL)
    {
        if(gameDLL)
        {
            bool freeResult = platform_free_dynamic_library(gameDLL);
            SM_ASSERT(freeResult, "Failed to free game.dll");
            gameDLL=nullptr;
            SM_TRACE("Freed game.dll");
        }

        while(!copy_file("game.dll", "game_load.dll", transientStorage))
        {
            _sleep(10);
        }
        SM_TRACE("Copied game.dll into game_load.dll");

        gameDLL=platform_load_dynamic_library("game_load.dll");
        SM_ASSERT(gameDLL,"Failed to load game.dll");
        
        update_game_ptr = (update_game_type*)platform_load_dynamic_function(gameDLL, "update_game");
        SM_ASSERT(update_game_ptr, "Failed to load update game");
        lastEditTimestampGameDLL= currentTimestampGameDLL;
    }
}


