#include "render_interface.h"
#include "input.h"

//##################################################################################################
//                                       Render Constants
//##################################################################################################

//##################################################################################################
//                                       Renderer Structs
//##################################################################################################

//##################################################################################################
//                                       Renderer Globals
//##################################################################################################
RenderData* renderData;

//##################################################################################################
//                                       Renderer Utility
//##################################################################################################
IVec2 screen_to_world(IVec2 screenPos)
{
    OrthograpicCamera2D camera = renderData->gameCamera;

    int xPos= (float)screenPos.x/
              (float)input ->screenSize.x*
              camera.dimensions.x; // [0; dimensions.x]

    //Offset using dimensions and position
    xPos += -camera.dimensions.x/2.0f+camera.position.x; 

    int yPos= (float)screenPos.y/
              (float)input ->screenSize.y*
              camera.dimensions.y; // [0; dimensions.x]

    //Offset using dimensions and position
    yPos -= camera.dimensions.y/2.0f+camera.position.y; 
    
    return {xPos,yPos};
}

//##################################################################################################
//                                       Renderer Functions
//##################################################################################################

void draw_quad(Vec2 pos, Vec2 size)
{
    Transform transform = {};
    transform.pos = pos-size/2.0f;
    transform.size=size;
    transform.atlasOffset= {0,0};
    transform.spriteSize={1,1}; //Indexing into white

    renderData->transforms.insert(renderData->transforms.begin(),transform);
}

void draw_quad(Transform transform)
{
    renderData->transforms.insert(renderData->transforms.begin(),transform);
}

void  draw_sprite(const char* spriteID, Vec2 pos)
{
    Sprite sprite = mapSprite[spriteID];

    Transform transform = {};   
    transform.pos=pos - vec_2(sprite.spriteSize)/2.0f;
    transform.size=vec_2(   sprite.spriteSize);
    transform.atlasOffset=sprite.atlasOffset;
    transform.spriteSize= sprite.spriteSize;

    renderData->transforms.insert(renderData->transforms.begin(),transform);
}

void  draw_sprite(const char* spriteID, IVec2 pos)
{
    draw_sprite(spriteID,vec_2(pos));
}


