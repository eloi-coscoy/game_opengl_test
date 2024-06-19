#pragma once
#include "assets.h"
#include "elowaaahlib.h"

//##################################################################################################
//                                       Render Constants
//##################################################################################################
constexpr int MAX_TRANSFORMS = 1000;

//##################################################################################################
//                                       Renderer Structs
//##################################################################################################
struct Transform
{
    IVec2 atlasOffset;
    IVec2 spriteSize;
    Vec2 pos;
    Vec2 size;
};

struct RenderData
{
    int transformCount;
    Transform transforms[MAX_TRANSFORMS];
};
//##################################################################################################
//                                       Renderer Globals
//##################################################################################################
static RenderData* renderData;

//##################################################################################################
//                                       Renderer Functions
//##################################################################################################
void  draw_sprite(SpriteID spriteID, Vec2 pos, Vec2 size)
{
    Sprite sprite = get_sprite(spriteID);

    Transform transform = {};   
    transform.pos=pos;
    transform.size=size;
    transform.atlasOffset=sprite.atlasOffset;
    transform.spriteSize= sprite.spriteSize;

    renderData->transforms[renderData->transformCount++] = transform;
}

void draw_collumspix(SpriteID spriteID, Vec2 pos, Vec2 size, float format)
{
    Sprite sprite = get_sprite(spriteID);

    Transform transform = {};   
    {
        transform.pos=pos;
        transform.size={2*format,2*format};
        transform.atlasOffset=sprite.atlasOffset;

        transform.spriteSize={2,2};

        renderData->transforms[renderData->transformCount++] = transform;
    }
    {
        transform.pos={pos.x+2*format,pos.y};
        transform.size={size.x-4*format,2*format};
        transform.atlasOffset={sprite.atlasOffset.x+2,sprite.atlasOffset.y};

        transform.spriteSize={1,2};

        renderData->transforms[renderData->transformCount++] = transform;
    }
    {
        transform.pos={pos.x+2*format+size.x-4*format,pos.y};
        transform.size={2*format,2*format};
        transform.atlasOffset={sprite.atlasOffset.x+3,sprite.atlasOffset.y};

        transform.spriteSize={2,2};

        renderData->transforms[renderData->transformCount++] = transform;
    }

    {
        transform.pos={pos.x,pos.y+size.y-2*format};
        transform.size={2*format,2*format};
        transform.atlasOffset={sprite.atlasOffset.x,sprite.atlasOffset.y+3};

        transform.spriteSize={2,2};

        renderData->transforms[renderData->transformCount++] = transform;
    }
    {
        transform.pos={pos.x+2*format,pos.y+size.y-2*format};
        transform.size={size.x-4*format,2*format};
        transform.atlasOffset={sprite.atlasOffset.x+2,sprite.atlasOffset.y+3};

        transform.spriteSize={1,2};

        renderData->transforms[renderData->transformCount++] = transform;
    }
    {
        transform.pos={pos.x+2*format+size.x-4*format,pos.y+2*format+size.y-4*format};
        transform.size={2*format,2*format};
        transform.atlasOffset={sprite.atlasOffset.x+3,sprite.atlasOffset.y+3};

        transform.spriteSize={2,2};

        renderData->transforms[renderData->transformCount++] = transform;
    }

    {
        transform.pos={pos.x,pos.y+ 2*format};
        transform.size={2*format,size.y-4*format};
        transform.atlasOffset={sprite.atlasOffset.x,sprite.atlasOffset.y+2};

        transform.spriteSize={2,1};

        renderData->transforms[renderData->transformCount++] = transform;
    }
    {
        transform.pos={pos.x+2*format+size.x-4*format,pos.y+ 2*format};
        transform.size={2*format,size.y-4*format};
        transform.atlasOffset={sprite.atlasOffset.x+3,sprite.atlasOffset.y+2};

        transform.spriteSize={2,1};

        renderData->transforms[renderData->transformCount++] = transform;
    }
    {
        transform.pos={pos.x+ 2*format,pos.y+ 2*format};
        transform.size={size.x-4*format,size.y-4*format};
        transform.atlasOffset={sprite.atlasOffset.x+2,sprite.atlasOffset.y+2};

        transform.spriteSize={1,1};

        renderData->transforms[renderData->transformCount++] = transform;
    }
}
