
#include "input.h"

//##################################################################################################
//                                       Input Structs
//##################################################################################################


//##################################################################################################
//                                       Input Globals
//##################################################################################################
Input* input ;

//##################################################################################################
//                                       Input Function
//##################################################################################################
bool key_pressed_this_frame(KeyCodeID keyCode)
{
    Key key = input->keys[keyCode];
    bool result = key.isDown && key.halfTransitionCount==1 || key.halfTransitionCount >1;
    return result;
}

bool key_released_this_frame(KeyCodeID keyCode)
{
    
    Key key = input->keys[keyCode];
    bool result = !key.isDown && key.halfTransitionCount==1 || key.halfTransitionCount >1;
    
    return result;
}

bool key_is_down(KeyCodeID keyCode)
{

    return  input->keys[keyCode].isDown;
}