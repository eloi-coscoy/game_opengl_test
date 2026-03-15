#pragma once
#include "assets.h"
#include "elowaaahlib.h"

//##################################################################################################
//                                       Render Constants
//##################################################################################################

//##################################################################################################
//                                       Renderer Structs
//##################################################################################################
struct OrthograpicCamera2D
{
    float zoom = 1.0f;
    Vec2 dimensions;
    Vec2 position;
};

struct Transform
{
    IVec2 atlasOffset;
    IVec2 spriteSize;
    Vec2 pos;
    Vec2 size;
};

struct RenderData
{
    OrthograpicCamera2D gameCamera;
    OrthograpicCamera2D uiCamera;
    std::vector<Transform> transforms;
};

//##################################################################################################
//                                       Renderer Globals
//##################################################################################################
extern RenderData* renderData;

//##################################################################################################
//                                       Renderer Utility
//##################################################################################################
IVec2 screen_to_world(IVec2 screenPos);
//##################################################################################################
//                                       Renderer Functions
//##################################################################################################

void draw_quad(Vec2 pos, Vec2 size);
void draw_quad(Transform transform);

void draw_sprite(const char* spriteID, Vec2 pos);
void draw_sprite(const char* spriteID, IVec2 pos);

void draw_collumspix(char* spriteID, Vec2 pos, Vec2 size, float format);