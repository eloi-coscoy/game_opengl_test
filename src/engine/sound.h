#pragma once
#include "elowaaahlib.h"
#include "platform.h"

//##################################################################################################
//                                       Sound Structs
//##################################################################################################

static constexpr int MAX_CONCURRENT_SOUND = 16;
static constexpr int SOUNDS_BUFFER_SIZE = MB(128);
static constexpr int MAX_SOUND_PATH_LENGTH = 256;

static constexpr float FADE_DURATION = 1.0f;

//##################################################################################################
//                                       Sound Structs
//##################################################################################################

enum SoundOptionBits
{
    SOUND_OPTION_FADE_OUT =BIT(0),
    SOUND_OPTION_FADE_IN =BIT(1),
    SOUND_OPTION_START =BIT(2),
    SOUND_OPTION_LOOP =BIT(3),

};
typedef int SoundOptions; 

struct Sound
{
    char file[MAX_SOUND_PATH_LENGTH];
    SoundOptions options;
    int size;
    char* data;
    float pitch=1.0f;
};

struct SoundState
{
    //Buffer containing all Sounds;
    int bytesUsed;
    char* allocatedsoundsBuffer;

    BumpAllocator* transientStorage;

    //Allocate sounds
    std::vector<Sound> allocatedSounds;

    //Used by the platform to determine when to start and stop sounds
    std::vector<Sound> playingSounds; 

    unsigned int globalVolume=100;
};

//##################################################################################################
//                                       Sound Globals
//##################################################################################################
extern SoundState* soundState;

//##################################################################################################
//                                       Sound Functions
//##################################################################################################

void play_sound(char* soundName,SoundOptions options=0);
void play_sound_pitch(char* soundName,float pitch,SoundOptions options=0);

void stop_sound(char* soundName);
void change_volume(int volume);
