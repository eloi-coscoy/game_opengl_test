#pragma once
#include "elowaaahlib.h"

//##################################################################################################
//                                       Assets Constants
//##################################################################################################

//##################################################################################################
//                                       Assets Structs
//##################################################################################################
enum SpriteID
{
    SPRITE_CANDYCANE,
    SPRITE_BALLBUSH,
    SPRITE_WOODCOLUMN,
    SPRITE_COUNT
};

struct Sprite 
{
    IVec2 atlasOffset;
    IVec2 spriteSize;
};

//##################################################################################################
//                                       Assets Functions
//##################################################################################################
Sprite get_sprite(SpriteID spriteID)
{
    Sprite sprite ={};
    switch(spriteID)
    {
        case SPRITE_CANDYCANE:
        {
            sprite.atlasOffset={0,0};
            sprite.spriteSize={16,16};
            break;
        }
        case SPRITE_BALLBUSH:
        {
            sprite.atlasOffset={32,0};
            sprite.spriteSize={16,16};
            break;
        }
        case SPRITE_WOODCOLUMN:
        {
            sprite.atlasOffset={16,0};
            sprite.spriteSize={5,5};
            break;
        }
    }
    return sprite;
}