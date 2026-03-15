#include "game.h"


//##################################################################################################
//                                       Game Globals
//##################################################################################################
GameState* gameState;
static bool updateTiles =false;

bool camerar=false;
//##################################################################################################
//                                       Game Functions
//##################################################################################################



bool just_pressed(GameInputType type)
{
    KeyMapping mapping = gameState->KeyMapping[type];
    for(int idx=0; idx<mapping.keys.size(); idx++)
    {
        if(input->keys[mapping.keys[idx]].justPressed)
        {
            return true;
        }
    }

    return false;
}

bool is_down(GameInputType type)
{
    KeyMapping mapping = gameState->KeyMapping[type];
    for(int idx=0; idx<mapping.keys.size(); idx++)
    {
        if(input->keys[mapping.keys[idx]].isDown)
         {
            return true;
        }
    }

    return false;
}

IVec2 get_grid_pos(IVec2 worldPos)
{
    return {worldPos.x/TILESIZE,worldPos.y/TILESIZE};
}

Tile* get_tile(int x, int y)
{
    Tile* tile = nullptr;

    if(x>=0&& x < WORLD_GRID.x && y >= 0 && y < WORLD_GRID.y)
    {
        tile = &gameState->worldGrid[x][y];
    }
    return tile;
}

Tile* get_tile(IVec2 worldPos)
{
    IVec2 gridPos = get_grid_pos(worldPos);
    return get_tile(gridPos.x, gridPos.y);
}



IRect get_player_rect()
{
    return
    {
        gameState->player.pos.x-2,
        gameState->player.pos.y-8,
        8,
        16
    };
}

IVec2 get_tile_pos(int x,int y)
{
    return {x*TILESIZE,y*TILESIZE};
}

IRect get_tile_rect(int x,int y)
{
    return {get_tile_pos(x,y), 8,8};
}
IRect get_tile_rect(IVec2 pos)
{
    return {get_tile_pos(pos.x,pos.y), 8,8};
}

IVec2 get_tile_grid_pos(int worldX,int worldY)
{
    return {worldX/TILESIZE,worldY/TILESIZE};
}
IVec2 get_tile_grid_pos(IVec2 worldPos)
{
    return get_tile_grid_pos(worldPos.x,worldPos.y);
}

std::random_device rd;
std::mt19937 gen(rd());
std::uniform_real_distribution<> distr(0.9, 1.1);

void init()
{
    renderData->gameCamera.dimensions= {WORLD_WIDTH,WORLD_HEIGHT};
    gameState->initialized=true;
    play_sound("First Steps",SOUND_OPTION_LOOP);

    



    //Key Mappings
    {
        gameState->KeyMapping[MOVE_UP].keys.push_back(KEY_Z);
        gameState->KeyMapping[MOVE_UP].keys.push_back(KEY_UP);
        gameState->KeyMapping[MOVE_DOWN].keys.push_back(KEY_S);
        gameState->KeyMapping[MOVE_DOWN].keys.push_back(KEY_DOWN);
        gameState->KeyMapping[MOVE_LEFT].keys.push_back(KEY_Q);
        gameState->KeyMapping[MOVE_LEFT].keys.push_back(KEY_LEFT);
        gameState->KeyMapping[MOVE_RIGHT].keys.push_back(KEY_D);
        gameState->KeyMapping[MOVE_RIGHT].keys.push_back(KEY_RIGHT);
        gameState->KeyMapping[MOUSE_LEFT].keys.push_back(KEY_MOUSE_LEFT);
        gameState->KeyMapping[MOUSE_RIGHT].keys.push_back(KEY_MOUSE_RIGHT);
        gameState->KeyMapping[MOUSE_MIDDLE].keys.push_back(KEY_TAB);
        gameState->KeyMapping[JUMP].keys.push_back(KEY_SPACE);

    }

    renderData->gameCamera.position.x=WORLD_WIDTH/2; 
    renderData->gameCamera.position.y=-WORLD_HEIGHT/2;

    //Solids
    {
        Solid solid = {};
        solid.spriteID= "Solid1";
        solid.keyframes.push_back({8*2,8*10});
        solid.keyframes.push_back({8*10,8*10});

        solid.pos={8*2,8*10};
        solid.prevPos={8*2,8*10};
        solid.speed.x=50.0f;
        gameState->solids.push_back({solid});

        solid={};
        solid.spriteID= "Solid2";
        solid.keyframes.push_back({12*20,8*10});
        solid.keyframes.push_back({12*20,8*20});
        solid.pos={12*20,8*10};
        solid.prevPos={12*20,8*10};
        solid.speed.y=50.0f;
        gameState->solids.push_back({solid});

    }
    

    IVec2 tilesPosition = {48,0};
    int i=0;
    for(int y = 0; y<5; y++)
    {
        for(int x=0; x<4; x++)
        {
            gameState->tileCoords[i]={tilesPosition.x+x*8,tilesPosition.y+y*8};
            i++;
        }
    }
    gameState->tileCoords[20]={tilesPosition.x,tilesPosition.y+5*8};
}

IRect get_solid_rect(Solid& solid)
{
    Sprite sprite= mapSprite[solid.spriteID];
    return {solid.pos- sprite.spriteSize/2,sprite.spriteSize};
}


void update()
{
    float dt = UPDATE_DELAY;
    //Player
    {
        Player& player= gameState->player;
        player.prevPos=player.pos;
        player.prevGrounded=player.grounded;
        player.grounded= false;
        static Vec2 remainder={};
        
        //Move x
        {
            IRect playerRect = get_player_rect();
            remainder.x += player.speed.x;
            int moveX = round(remainder.x);
            if(moveX!=0)
            {
                remainder.x-=moveX;
                int moveSign = sign(moveX);
                bool collisionHappened = false;

                // Move the player in Y until collision or moveY is exhausted
                auto movePlayerX=[&]
                {
                    while(moveX)
                    {
                        playerRect.pos.x += moveSign;

                        //Test collision against Solids
                        {
                            for(auto& solid:gameState->solids)
                            {
                                IRect solidRect = get_solid_rect(solid);
                                if(rect_collision(playerRect,solidRect))
                                {
                                    player.speed.x=0;
                                    return;
                                }
                            }
                        }

                        //Loop through local Tiles
                        IVec2 playerGridPos = get_grid_pos(player.pos);
                        for(int x= playerGridPos.x-1;x<=playerGridPos.x+1;x++)
                        {
                            for(int y= playerGridPos.y-1;y<=playerGridPos.y+1;y++)
                            {
                                Tile* tile = get_tile(x,y);

                                if(!tile || !tile->isVisible)
                                {
                                    continue;
                                }

                                IRect tileRect = get_tile_rect(x,y);
                                if(rect_collision(playerRect,tileRect))
                                {
                                    player.speed.x=0;
                                    return;
                                }
                            }
                        }
                        //Move the Player
                        player.pos.x += moveSign;
                        moveX -= moveSign;
                    }
                };
                movePlayerX();
            }
        }
        //Move Y
        {
            IRect playerRect = get_player_rect();
            remainder.y += player.speed.y;
            int moveY = round(remainder.y);
            if(moveY==0 && player.prevGrounded)
            {
                player.grounded=true;
            }
            if(moveY!=0)
            {
                remainder.y-=moveY;
                int moveSign = sign(moveY);
                bool collisionHappened = false;

                // Move the player in Y until collision or moveY is exhausted
                auto movePlayerY=[&]
                {
                    while(moveY)
                    {
                        playerRect.pos.y += moveSign;

                        //Test collision against Solids
                        {
                            for(auto& solid:gameState->solids)
                            {
                                IRect solidRect = get_solid_rect(solid);
                                if(rect_collision(playerRect,solidRect))
                                {
                                    //Moving down/falling
                                    if(player.speed.y>0.0f)
                                    {
                                        player.grounded=true;
                                    }
                                    player.speed.y=0;
                                    return;
                                }
                            }
                        }

                        //Loop through local Tiles
                        IVec2 playerGridPos = get_grid_pos(player.pos);
                        for(int x= playerGridPos.x-1;x<=playerGridPos.x+1;x++)
                        {
                            for(int y= playerGridPos.y-2;y<=playerGridPos.y+2;y++)
                            {
                                Tile* tile = get_tile(x,y);

                                if(!tile || !tile->isVisible)
                                {
                                    continue;
                                }
                                IRect tileRect = get_tile_rect(x,y);
                                if(rect_collision(playerRect,tileRect))
                                {
                                    //Moving down/falling
                                    if(player.speed.y>0.0f)
                                    {
                                        player.grounded=true;
                                    }
                                    player.speed.y=0;
                                    return;
                                }
                            }
                        }
                        //Move the Player
                        player.pos.y += moveSign;
                        moveY -= moveSign;
                    }
                };
                movePlayerY();
            }
        }
                
    }

    //Solid
    {
        Player& player = gameState->player;
        player.solidSpeed={};
        for(int solidIdx=0; solidIdx< (int)gameState->solids.size(); solidIdx++)
        {
            Solid& solid = gameState->solids[solidIdx];
            solid.prevPos=solid.pos;
            
            IRect solidRect = get_solid_rect(solid);
            solidRect.pos -=1;
            solidRect.size +=2;
            int nextKeyframesIdx = solid.keyframesIdx+1;
            nextKeyframesIdx %= solid.keyframes.size();

            //Move X
            {
                solid.remainder.x += solid.speed.x*dt;
                int moveX = round(solid.remainder.x);
                if(moveX!=0)
                {
                    solid.remainder.x-= moveX;
                    int moveSign= sign(solid.keyframes[nextKeyframesIdx].x -
                                       solid.keyframes[solid.keyframesIdx].x);

                    // Move the player in X until collision or moveX is exhausted
                    auto moveSolidX = [&]
                    {
                        while(moveX)
                        {
                            IRect playerRect = get_player_rect();
                            bool standingOnTop = 
                            playerRect.pos.y-1+playerRect.size.y==solidRect.pos.y;
                            solidRect.pos.x += moveSign;
                            
                            // Collision happend on left or right, push the player
                            bool tileCollision = false;
                            if(rect_collision(playerRect, solidRect))
                            {
                                //Move the player rect
                                playerRect.pos.x+=moveSign;
                                player.solidSpeed.x=solid.speed.x*static_cast<float>(moveSign)/20.0f;

                                //Check for collision, if yes, destroy the player
                                //Loop through local Tiles
                                IVec2 playerGridPos = get_grid_pos(player.pos);
                                for(int x=playerGridPos.x-1;x<= playerGridPos.x+1;x++)
                                {
                                    for(int y=playerGridPos.y-2;y<= playerGridPos.y+2;y++)
                                    {
                                        Tile* tile = get_tile(x,y);
                                        if(!tile || !tile->isVisible)
                                        {
                                            continue;
                                        }
                                        IRect tileRect = get_tile_rect(x,y);
                                        if(rect_collision(playerRect,tileRect))
                                        {
                                            tileCollision=true;
                                            if(!standingOnTop)
                                            {
                                                player.pos= {WORLD_WIDTH/2,WORLD_HEIGHT/2};
                                            }
                                        }
                                    }
                                }
                                if(!tileCollision)
                                {
                                    //Actually move the player
                                    player.pos.x+=moveSign;
                                }
                            }
                            solid.pos.x+=moveSign;
                            moveX-=1;
                            if(solid.pos.x == solid.keyframes[nextKeyframesIdx].x)
                            {
                                solid.keyframesIdx=nextKeyframesIdx;
                                nextKeyframesIdx++;
                                nextKeyframesIdx%= solid.keyframes.size();
                            }
                        }
                    }; 
                    moveSolidX();
                }
            }
             //Move Y
            {
                solid.remainder.y += solid.speed.y*dt;
                int moveY = round(solid.remainder.y);
                if(moveY!=0)
                {
                    solid.remainder.y-= moveY;
                    int moveSign= sign(solid.keyframes[nextKeyframesIdx].y -
                                       solid.keyframes[solid.keyframesIdx].y);

                    // Move the player in Y until collision or moveY is exhausted
                    auto moveSolidY = [&]
                    {
                        while(moveY)
                        {
                            IRect playerRect = get_player_rect();
                            solidRect.pos.x += moveSign;
                            bool collisionHappened = false;
                            if(rect_collision(playerRect, solidRect))
                            {
                                //Move the player rect
                                player.pos.y+=moveSign;
                                player.solidSpeed.y=solid.speed.y*static_cast<float>(moveSign)/40.0f;

                                //Check for collision, if yes, destroy the player
                                //Loop through local Tiles
                                IVec2 playerGridPos = get_grid_pos(player.pos);
                                for(int x=playerGridPos.x-1;x<= playerGridPos.x+1;x++)
                                {
                                    for(int y=playerGridPos.y-2;y<= playerGridPos.y+2;y++)
                                    {
                                        Tile* tile = get_tile(x,y);
                                        if(!tile || !tile->isVisible)
                                        {
                                            continue;
                                        }
                                        IRect tileRect = get_tile_rect(x,y);
                                        if(rect_collision(playerRect,tileRect))
                                        {
                                            if(playerRect.pos.y-1+playerRect.size.y<=tileRect.pos.y)
                                            {
                                                printf("in \n");
                                                if(playerRect.pos.y-1+playerRect.size.y<=solidRect.pos.y)
                                                {
                                                    if(moveSign==-1)
                                                    {
                                                        continue;
                                                    }
                                                    if(!collisionHappened)
                                                    {
                                                    player.pos.y-=3;
                                                    }
                                                    collisionHappened = true;                                    
                                                    continue;
                                                }
                                            }
                                            player.pos= {WORLD_WIDTH/2,WORLD_HEIGHT/2};
                                        }
                                    }
                                }
                            }
                            if(collisionHappened)
                            {
                                player.pos.y+=moveSign;
                            }
                                solid.pos.y+=moveSign;
                            moveY-=1;
                            if(solid.pos.y == solid.keyframes[nextKeyframesIdx].y)
                            {
                                solid.keyframesIdx=nextKeyframesIdx;
                                nextKeyframesIdx++;
                                nextKeyframesIdx%= solid.keyframes.size();
                            }
                        }
                    }; 
                    moveSolidY();
                }
            }
        }
    }
    if(updateTiles)
    {
        // Neighbouring Tiles        Top        Left       Right      Bottom
        int neighBourOffsets[24]= { 0,-1,       -1,0,       1,0,        0,1,
        //                         Topleft    Topright  Bottomleft  Bottomright 
                                   -1,-1,       1,-1,       -1,1,       1,1,
        //                         Top2         Left2      Right2      Bottom2
                                    0,-2,       -2,0,       2,0,        0,2};

        //TopLeft = BIT(4)= 16
        //Topright = BIT(5)= 32
        //BottomLeft = BIT(6) = 64
        //BottomRight = BIT(7) = 128;

        for(int y=0; y<WORLD_GRID.y;y++)
        {
            for(int x=0; x<WORLD_GRID.x;x++)
            {
                Tile* tile = get_tile(x,y);
                if(!tile->isVisible)
                {
                    continue;
                }

                tile->neighbourMask=0;
                int neighbourCount=0;
                int extendedNeighbourCount = 0;
                int emptyNeighbourSlot = 0;

                // Look at the surrounding 12 Neihgbours
                for(int n= 0; n<12;n++)
                {
                    Tile* neighbour = get_tile(x+neighBourOffsets[n*2],
                                               y+neighBourOffsets[n*2+1]);

                    //No neighbour means the egdge of the world
                    if(neighbour && neighbour->isVisible)
                    {
                        tile->neighbourMask |= BIT(n);
                        if(n<8) //Counting direct Neighbours
                        {
                            neighbourCount++;
                        }
                        else //Counting neighbours 1 tile away
                        {
                            extendedNeighbourCount++;
                        }
                    }
                    else if(n<8)
                    {
                        emptyNeighbourSlot=n;
                    }  
                }
                if(neighbourCount==7 && emptyNeighbourSlot>= 4) //we have corner
                {
                    tile->neighbourMask= 16+(emptyNeighbourSlot-4);
                }
                else if(neighbourCount==8 && extendedNeighbourCount== 4)
                {
                    tile->neighbourMask=20;
                }
                else
                {
                    tile->neighbourMask = tile->neighbourMask & 0b1111;
                }
            }
        }
    }
    
    
}


void event()
{
    float dt = UPDATE_DELAY;
    Player& player= gameState->player;
    constexpr float runSpeed = 2.0f;
    constexpr float runAcceleration = 10.0f;
    constexpr float runReduce = 22.0f;
    constexpr float flyReduce = 11.0f;
    constexpr float gravity = 10.0f;
    constexpr float fallSpeed = 3.6f;
    constexpr float jumpSpeed = -1.0f;


    if(is_down(MOVE_LEFT))
    {
        float mult = 1.0f;
        if(player.speed.x>0.0f)
        {
            mult = 3.0f;
        }
        player.speed.x= approach(player.speed.x, -runSpeed, runAcceleration* mult*dt);
    }

    if(is_down(MOVE_RIGHT))
    {
        float mult = 1.0f;
        if(player.speed.x<0.0f)
        {
            mult = 3.0f;
        }
        player.speed.x= approach(player.speed.x, runSpeed, runAcceleration* mult*dt);
    }

    

    if(just_pressed(MOUSE_MIDDLE))
    {
        player.pos={WORLD_WIDTH/2,WORLD_HEIGHT/2};
        printf("Mpos:%d;%d,Rpos:%d;%d,Rpos:%f;%f\n\n",input->mousePosWorld.x,input->mousePosWorld.y,gameState->player.pos.x,gameState->player.pos.y,renderData->gameCamera.position.x,renderData->gameCamera.position.y);
        camerar=true;
    }

    

    if(just_pressed(JUMP)&& player.grounded)
    {
        player.speed.y = jumpSpeed;
        player.speed.x+= player.solidSpeed.x   ;
        player.speed.y+= player.solidSpeed.y;
        play_sound_pitch("jump", distr(gen));
        player.grounded=false;
    }

    if(!is_down(MOVE_LEFT)&& !is_down(MOVE_RIGHT))
    {
        if(player.grounded)
        {
            player.speed.x = approach(player.speed.x, 0,runReduce*dt);
        }
        else
        {
            player.speed.x = approach(player.speed.x,0,flyReduce*dt);
        }
    }

    //Gravity
    player.speed.y = approach(player.speed.y, fallSpeed, gravity*dt);


    if(is_down(MOUSE_LEFT))
    {
        IVec2 mousePosWorld = input->mousePosWorld;
        Tile* tile = get_tile(mousePosWorld);
        //printf("dessine \n");
        if(tile && !rect_collision(get_tile_rect(get_tile_grid_pos(mousePosWorld)),get_player_rect()))
        {
            tile->isVisible = true;
            updateTiles = true;
        }
    }

    if(is_down(MOUSE_RIGHT))
    {
        IVec2 mousePosWorld = input->mousePosWorld;
        Tile* tile = get_tile(mousePosWorld);
        if(tile)
        {
            tile->isVisible = false;
            updateTiles = true;
        }
    }
}

void render()
{
    //Drawing Tileset
    for(int y=0; y<WORLD_GRID.y;y++)
        {
            for(int x=0; x<WORLD_GRID.x;x++)
            {
                Tile* tile = get_tile(x,y);
                if(!tile->isVisible)
                {
                    continue;
                }
                Transform transform={};
                transform.pos={x*(float)TILESIZE,y*(float)TILESIZE};
                transform.size={8,8};
                transform.spriteSize={8,8};
                transform.atlasOffset= gameState->tileCoords[tile->neighbourMask];
                draw_quad(transform);
            }
        }
        float interpolatedDT= (float)(gameState->updateTimer/UPDATE_DELAY);
        Player& player = gameState->player;
        draw_sprite("Lezard",player.pos);
        for(auto& solid: gameState->solids)
        {
            IVec2 solidPos=lerp(solid.prevPos,solid.pos, interpolatedDT);
            draw_sprite(solid.spriteID,solid.pos);
        }
}


//##################################################################################################
//                                       Game Functions(exposed)
//##################################################################################################
EXPORT_FN void update_game(GameState* gameStateIn, RenderData* renderDataIn, Input* inputIn,SoundState* soundStateIn, float dt)
{
    if(renderData!=renderDataIn)
    {
        renderData=renderDataIn;
        input=inputIn;
        gameState=gameStateIn;
        soundState=soundStateIn;
        initMap(mapSprite);
    }


    if(!gameState->initialized)
    {
       init();
    }

    //Fixed Update Loop
    {
    gameState->updateTimer +=dt;
    while(gameState->updateTimer>= UPDATE_DELAY)
        {
            gameState->updateTimer-=UPDATE_DELAY;
            event();
            update();
            //Relative mouse here, because more frames than simulations
            input->relMouse=input->mousePos-input->prevMousePos;
            input->prevMousePos=input->mousePos;
        
            //Clear the transitionCount for every keys
            {
                for(int keyCode=0;keyCode<KEY_COUNT;keyCode++)
                {
                    input->keys[keyCode].justReleased=false;
                    input->keys[keyCode].justPressed=false;
                    input->keys[keyCode].halfTransitionCount=0;
                }
            }
        }
    }
    
if(camerar)
    {
    renderData->gameCamera.position={static_cast<float>(gameState->player.pos.x),-static_cast<float>(gameState->player.pos.y)};
    }
    render();
}