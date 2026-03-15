#pragma once

#include <iostream>
#include <map>
#include <array>
#include <vector>
#include <string>
#include <random>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

//##################################################################################################
//                                       Defines
//##################################################################################################
constexpr int NUM_CHANNELS = 2;
constexpr int SAMPLE_RATE = 44100;

//##################################################################################################
//                                       Defines
//##################################################################################################

#ifdef _WIN32
#define DEBUG_BREAK() __debugbreak()
#define EXPORT_FN __declspec(dllexport)
#elif __linux__
#define DEBUG_BREAK() __builtin_debugtrap()
#elif __APPLE__
#define DEBUG_BREAK() __builtin_trap()
#endif

#define ArraySize(x) (sizeof((x))/sizeof((x)[0]))

using b8=char;
#define BIT(x) 1 << (x)

#define KB(x) ((unsigned long long)1024* x)
#define MB(x) ((unsigned long long)1024 *KB(x))
#define GB(x) ((unsigned long long)1024 *MB(x))


//##################################################################################################
//                                       Logging
//##################################################################################################
enum TextColor
{
    TEXT_COLOR_BLACK,
    TEXT_COLOR_RED,
    TEXT_COLOR_GREEN,
    TEXT_COLOR_BLUE,
    TEXT_COLOR_YELLOW,
    TEXT_COLOR_MAGENTA,
    TEXT_COLOR_CYAN,
    TEXT_COLOR_WHITE,
    TEXT_COLOR_BRIGHT_BLACK,
    TEXT_COLOR_BRIGHT_RED,
    TEXT_COLOR_BRIGHT_GREEN,
    TEXT_COLOR_BRIGHT_BLUE,
    TEXT_COLOR_BRIGHT_YELLOW,
    TEXT_COLOR_BRIGHT_MAGENTA,
    TEXT_COLOR_BRIGHT_CYAN,
    TEXT_COLOR_BRIGHT_WHITE,
    TEXT_COLOR_COUNT,
};

template<typename ...Args>
void _log(char* prefix, char* msg, TextColor textColor, Args... args);

#define SM_TRACE(msg,...) _log("TRACE: ", msg, TEXT_COLOR_GREEN, ##__VA_ARGS__);
#define SM_WARN(msg,...) _log("WARNING: ", msg, TEXT_COLOR_YELLOW, ##__VA_ARGS__);
#define SM_ERROR(msg,...) _log("ERROR: ", msg, TEXT_COLOR_RED, ##__VA_ARGS__);

#define SM_ASSERT(x,msg, ...)       \
{                                   \
if(!(x)){                           \
    SM_ERROR(msg, ##__VA_ARGS__);   \
    DEBUG_BREAK();                  \
}                                   \
}




//##################################################################################################
//                                       Bump Allocator
//##################################################################################################

struct BumpAllocator
{
    size_t capacity;
    size_t used;
    char *memory;
};

BumpAllocator make_bump_allocator(size_t size);

char* bump_alloc(BumpAllocator* bumpAllocator, size_t size);

//##################################################################################################
//                                       File I/O
//##################################################################################################

long long get_timestamp(const char* file);

bool file_exists(const char* filePath);

long get_file_size(const char* filePath);

char* read_file(const char* filePath, int* fileSize, char* buffer);

char* read_file(const char* filePath, int* fileSize, BumpAllocator* bumpAllocator);

void write_file(const char* filePath, char* buffer, int size);

bool copy_file(char* fileName, char* outputName, char* buffer);

bool copy_file(char* fileName, char* outputName, BumpAllocator* bumpAllocator);

//##################################################################################################
//                                       Math stuff
//##################################################################################################
long long max(long long a, long long b);

float max(float a, float b);

float max(int a, int b);

float min(float a, float b);

float min(int a, int b);

int sign(int x);

float sign(float x);

float approach(float current, float target, float increase);

struct Vec2
{
    float x;
    float y;
    Vec2 operator/(float scalar);

    Vec2 operator-(Vec2 other);

    Vec2 operator+(Vec2 other);
};

struct IVec2
{
    int x;
    int y;
    IVec2 operator/(int scalar);
    IVec2& operator-=(int value);
    IVec2& operator+=(int value);
    IVec2 operator*(int value);
    IVec2 operator-(IVec2 other);
    IVec2 operator+(IVec2 other);
};

Vec2 vec_2(IVec2 v);

Vec2 lerp(Vec2 a, Vec2 b, float t);

IVec2 lerp(IVec2 a,IVec2 b , float t);

float lerp(float a, float b, float t);

struct Vec4
{
    union 
    {
        float values[4];
        struct 
        {
            float x;
            float y;
            float z;
            float w;
        };

        struct 
        {
            float r;
            float g;
            float b;
            float a;
        };
    };
    float& operator[](int idx);
};



struct Mat4
{
    union
    {
        Vec4 values[4];
        struct
        {
            float ax;
            float bx;
            float cx;
            float dx;

            float ay;
            float by;
            float cy;
            float dy;

            float az;
            float bz;
            float cz;
            float dz;

            float aw;
            float bw;
            float cw;
            float dw;
        };
    };
    Vec4& operator[](int col);
};

struct Rect
{
    Vec2 pos;
    Vec2 size;
};

struct IRect
{
    IVec2 pos;
    IVec2 size;
};


Mat4 orthographic_projection(float left, float right, float top, float bottom);


bool point_in_rect(Vec2 point, Rect rect);

bool point_in_rect(IVec2 point, IRect rect);

bool rect_collision(IRect a, IRect b);

double get_delta_time();


//##################################################################################################
//                                       Wav File stuff
//##################################################################################################
//Wave Files are seperated into chunks,
//struct chunk
//{
//  unsigned int id;
//  unsigned int size;
//  ...
//};
//We are ASSUMING!!!! That we have a "Riff Chunk"
//Follow by a "Format Chunk" followed by a 
//"Data Chunk", this CAN! be wrong ofc
struct WAVHeader
{
    //Riff Chunk
    unsigned int riffChunkId;
    unsigned int riffChunkSize;
    unsigned int format;

    //Format Chunk
    unsigned int formatChunkId;
    unsigned int formatChunkSize;
    unsigned short audioFormat;
    unsigned short numChannels;
    unsigned int sampleRate;
    unsigned int byteRate;
    unsigned short blockAlign;
    unsigned short bitsPerSample;

    //Data Chunk
    unsigned char dataChunkId[4];
    unsigned int dataChunkSize;
};

struct WAVFile
{
    WAVHeader header;
    char dataBegin;
};

WAVFile* load_wav(const char* path, BumpAllocator* bumpAllocator);