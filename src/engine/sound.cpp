
#include "sound.h"

//##################################################################################################
//                                       Sound Globals
//##################################################################################################
SoundState* soundState;
//##################################################################################################
//                                       Sound Functions
//##################################################################################################



void play_sound(char* soundName, SoundOptions options)
{
    SM_ASSERT(soundName, "No Sound Name supplied!");

    //We can stop sound using this function but if no
    //options are supplied, at least SOUND_OPTION_START
    // should be used
    options= options? options: SOUND_OPTION_START;
    if(!(options & SOUND_OPTION_START) &&
       !(options & SOUND_OPTION_FADE_IN) &&
       !(options & SOUND_OPTION_FADE_OUT))
    {
        options |= SOUND_OPTION_START;
    }

    Sound sound = {};
    sound.options= options;
    printf("pitch,%f\n",sound.pitch);
    printf("options:%d,%d\n",sound.options,SOUND_OPTION_START);
    sprintf_s(sound.file, ArraySize(sound.file), "assets/sounds/%s.wav", soundName);

    //Look for existing sound to play
    for(int soundIDX=0; soundIDX<soundState->allocatedSounds.size();soundIDX++)
    {
        Sound allocatedSound= soundState->allocatedSounds[soundIDX];
        if(strcmp(allocatedSound.file, sound.file)==0)
        {
            //Use allocated Sound
            allocatedSound.options = sound.options;
            soundState->playingSounds.push_back(allocatedSound);
            return;
        }
    }
    //Couldn't find a Sound, Load WAV file if present and allocate
    WAVFile* wavFile = load_wav(sound.file, soundState->transientStorage);
    if(wavFile)
    {
        if(wavFile->header.dataChunkSize>SOUNDS_BUFFER_SIZE-soundState->bytesUsed)
        {
            SM_ASSERT(0, "Exhausted Sounds Buffer!\n");
            return;
        }
        sound.size=wavFile->header.dataChunkSize;
        sound.data= &soundState->allocatedsoundsBuffer[soundState->bytesUsed];
        soundState->bytesUsed += sound.size;
        memcpy(sound.data,&wavFile->dataBegin,sound.size);

        soundState->allocatedSounds.push_back(sound);
        soundState->playingSounds.push_back(sound);
    }
}

void play_sound_pitch(char* soundName,float pitch,SoundOptions options)
{
    SM_ASSERT(soundName, "No Sound Name supplied!");

    //We can stop sound using this function but if no
    //options are supplied, at least SOUND_OPTION_START
    // should be used
    options= options? options: SOUND_OPTION_START;
    if(!(options & SOUND_OPTION_START) &&
       !(options & SOUND_OPTION_FADE_IN) &&
       !(options & SOUND_OPTION_FADE_OUT))
    {
        options |= SOUND_OPTION_START;
    }

    Sound sound = {};
    sound.options= options;
    sound.pitch=pitch;
    sprintf_s(sound.file, ArraySize(sound.file), "assets/sounds/%s.wav", soundName);

    //Look for existing sound to play
    for(int soundIDX=0; soundIDX<soundState->allocatedSounds.size();soundIDX++)
    {
        Sound allocatedSound= soundState->allocatedSounds[soundIDX];
        if(strcmp(allocatedSound.file, sound.file)==0)
        {
            //Use allocated Sound
            allocatedSound.options = sound.options;
            allocatedSound.pitch = sound.pitch;
            soundState->playingSounds.push_back(allocatedSound);
            return;
        }
    }
    //Couldn't find a Sound, Load WAV file if present and allocate
    WAVFile* wavFile = load_wav(sound.file, soundState->transientStorage);
    if(wavFile)
    {
        if(wavFile->header.dataChunkSize>SOUNDS_BUFFER_SIZE-soundState->bytesUsed)
        {
            SM_ASSERT(0, "Exhausted Sounds Buffer!\n");
            return;
        }
        sound.size=wavFile->header.dataChunkSize;
        sound.data= &soundState->allocatedsoundsBuffer[soundState->bytesUsed];
        soundState->bytesUsed += sound.size;
        memcpy(sound.data,&wavFile->dataBegin,sound.size);

        soundState->allocatedSounds.push_back(sound);
        soundState->playingSounds.push_back(sound);
    }
}



void stop_sound(char* soundName)
{
    return play_sound(soundName, SOUND_OPTION_FADE_OUT);
}

void change_volume(int volume)
{
    soundState->globalVolume=volume;
}