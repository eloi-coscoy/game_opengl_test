#include "elowaaahlib.h"
#include <chrono>


//##################################################################################################
//                                       Defines
//##################################################################################################


//##################################################################################################
//                                       Logging
//##################################################################################################


template<typename ...Args>
void _log(char* prefix, char* msg, TextColor textColor, Args... args){
    static char* TextColorTable[TEXT_COLOR_COUNT]=
    {
    "\x1b[30m",  //TEXT_COLOR_BLACK,
    "\x1b[31m",  //TEXT_COLOR_RED,
    "\x1b[32m",  //TEXT_COLOR_GREEN,
    "\x1b[34m",  //TEXT_COLOR_BLUE,
    "\x1b[33m",  //TEXT_COLOR_YELLOW,
    "\x1b[35m",  //TEXT_COLOR_MAGENTA,
    "\x1b[36m",  //TEXT_COLOR_CYAN,
    "\x1b[37m",  //TEXT_COLOR_WHITE,
    "\x1b[90m",  //TEXT_COLOR_BRIGHT_BLACK,
    "\x1b[91m",  //TEXT_COLOR_BRIGHT_RED,
    "\x1b[92m",  //TEXT_COLOR_BRIGHT_GREEN,
    "\x1b[93m",  //TEXT_COLOR_BRIGHT_BLUE,
    "\x1b[94m",  //TEXT_COLOR_BRIGHT_YELLOW,
    "\x1b[95m",  //TEXT_COLOR_BRIGHT_MAGENTA,
    "\x1b[96m",  //TEXT_COLOR_BRIGHT_CYAN,
    "\x1b[97m",  //TEXT_COLOR_BRIGHT_WHITE,
    };

    char formatBuffer[8192]={};
    snprintf(formatBuffer,sizeof(formatBuffer), "%s %s %s \033[0m", TextColorTable[textColor], prefix, msg);

    char textBuffer[8192]={};
    snprintf(textBuffer,sizeof(textBuffer), formatBuffer,args...);
    puts(textBuffer);
}




//##################################################################################################
//                                       Bump Allocator
//##################################################################################################



BumpAllocator make_bump_allocator(size_t size)
{
    BumpAllocator ba = {};

    ba.memory = (char*)(malloc(size));
    if(ba.memory){
        ba.capacity=size;
        memset(ba.memory,0,size);
    }else{
        SM_ASSERT(false, "Failed to allocate memory")
    }
    return ba;
}

char* bump_alloc(BumpAllocator* bumpAllocator, size_t size)
{
    char* result= nullptr;
    size_t allignedSize= size + 7 & ~ 7; //This make sure the first 4 bits are 0
    if(bumpAllocator->used+allignedSize<=bumpAllocator->capacity)
    {
        result = bumpAllocator->memory+bumpAllocator->used;
        bumpAllocator->used+=allignedSize;
    }else
    {
        SM_ASSERT(false, "BumpAllocator is full");
    }


    return result;
}

//##################################################################################################
//                                       File I/O
//##################################################################################################

long long get_timestamp(const char* file)
{
    struct stat file_stat ={};
    stat(file, &file_stat);
    return file_stat.st_mtime;
}

bool file_exists(const char* filePath)
{
    SM_ASSERT(filePath, "No filePath supplied");

    auto file = fopen(filePath, "rb");
    if(!file)
    {
        return false;
    }
    fclose(file);
    return true;
}

long get_file_size(const char* filePath)
{
    SM_ASSERT(filePath, "No filePath supplied");

    long fileSize=0;
    auto file = fopen(filePath, "rb");
    if(!file)
    {
        SM_ERROR("Failed opening File : %s", filePath);
        return 0;
    }
    fseek(file, 0, SEEK_END);
    fileSize= ftell(file);
    fseek(file, 0, SEEK_SET);
    fclose(file);

    return fileSize;
}

char* read_file(const char* filePath, int* fileSize, char* buffer)
{
    SM_ASSERT(filePath, "No filePath supplied");
    SM_ASSERT(fileSize, "No fileSize supplied");
    SM_ASSERT(buffer, "No buffer supplied");

    *fileSize=0;
    auto file = fopen(filePath, "rb");
    if(!file)
    {
        SM_ERROR("Failed opening File : %s", filePath);
        return 0;
    }
    fseek(file,0,SEEK_END);
    *fileSize= ftell(file);
    printf("ftell:%d\n",*fileSize);
    fseek(file,0,SEEK_SET);

    memset(buffer, 0, *fileSize+1);
    fread(buffer, sizeof(char), *fileSize,file);
    // printf("fread:%d\n",));
    // printf("buffer:%x\n",buffer);
    fclose(file);
    return buffer;
}

char* read_file(const char* filePath, int* fileSize, BumpAllocator* bumpAllocator)
{
    char* file = nullptr;
    long fileSize2 = get_file_size(filePath);

    if(fileSize2){
        char* buffer= bump_alloc(bumpAllocator, fileSize2+1);
        file = read_file(filePath, fileSize, buffer);
    }
    return file;
}

void write_file(const char* filePath, char* buffer, int size)
{
    SM_ASSERT(filePath, "No filePath supplied");
    SM_ASSERT(buffer, "No buffer supplied");
    auto file = fopen(filePath, "wb");
    if(!file)
    {
        SM_ERROR("Failed opening File : %s", filePath);
        return;
    }

    fwrite(buffer, sizeof(char),size, file);
    fclose(file);
}

bool copy_file(char* fileName, char* outputName, char* buffer)
{
    int fileSize=0;
    char* data = read_file(fileName, &fileSize, buffer);

    auto outputFile = fopen(outputName, "wb");
    if(!outputFile)
    {
        SM_ERROR("Failed opening File : %s", outputName);
        return false;
    }

    int result = fwrite(data, sizeof(char),fileSize, outputFile);
    if(!result)
    {
        SM_ERROR("Failed opening File : %s", outputName);
        return false;
    }

    fclose(outputFile);
    return true;
}

bool copy_file(char* fileName, char* outputName, BumpAllocator* bumpAllocator)
{
    char* file =0;
    long fileSize2= get_file_size(fileName);
    if(fileSize2)
    {
        char* buffer = bump_alloc(bumpAllocator, fileSize2+1);
        return copy_file(fileName, outputName, buffer);
    }

    return false;
}

//##################################################################################################
//                                       Math stuff
//##################################################################################################
long long max(long long a, long long b)
{
    if(a>b)
    {
        return a;
    }
    return b;
}

float max(float a, float b)
{
    if(a>b)
    {
        return a;
    }
    return b;
}

float max(int a, int b)
{
    if(a>b)
    {
        return a;
    }
    return b;
}

float min(float a, float b)
{
    if(a<b)
    {
        return a;
    }
    return b;
}

float min(int a, int b)
{
    if(a<b)
    {
        return a;
    }
    return b;
}


int sign(int x)
{
    return (x>=0)? 1: -1;
}

float sign(float x)
{
    return (x>=0.0f)? 1.0f: -1.0f;
}

float approach(float current, float target, float increase)
{
    if(current<target)
    {
        return min(current+increase,target);
    }
    return max(current-increase, target);
}


float lerp(float a, float b, float t)
{
    return a+(b-a)*t;
}

Vec2 Vec2::operator/(float scalar)
{
    return {x/scalar,y/scalar};
}
Vec2 Vec2::operator-(Vec2 other)
{
    return {x-other.x,y-other.y};
}
Vec2 Vec2::operator+(Vec2 other)
{
    return {x+other.x,y+other.y};
}


IVec2 IVec2::operator/(int scalar)
{
    return {x/scalar,y/scalar};
}

IVec2 IVec2::operator*(int scalar)
{
    return {x*scalar,y*scalar};
}

IVec2& IVec2::operator-=(int value)
{
    x-= value;
    y-=value;
    return *this;
}

IVec2& IVec2::operator+=(int value)
{
    x+= value;
    y+=value;
    return *this;
}

IVec2 IVec2::operator-(IVec2 other)
{
    return {x-other.x,y-other.y};
}

IVec2 IVec2::operator+(IVec2 other)
{
    return {x+other.x,y+other.y};
}


Vec2 vec_2(IVec2 v)
{
    return Vec2{(float)v.x, (float)v.y};
}

Vec2 lerp(Vec2 a, Vec2 b, float t)
{
    Vec2 result;
    result.x = lerp(a.x,b.x,t);
    result.y = lerp(a.y,b.y,t);
    return result;
}

IVec2 lerp(IVec2 a, IVec2 b, float t)
{
    IVec2 result;
    result.x = (int)floorf(lerp((float)a.x,(float)b.x,t));
    result.y = (int)floorf(lerp((float)a.y,(float)b.y,t));
    return result;
}


float& Vec4::operator[](int idx)
{
    return values[idx];
}



Vec4& Mat4::operator[](int col)
{
    return values[col];
}

Mat4 orthographic_projection(float left, float right, float top, float bottom)
{
    Mat4 result ={};
    result.aw = -(right+left)/(right-left);
    result.bw = (top+bottom)/(top-bottom);
    result.cw = 0.0f;//Near Plane
    result[0][0]=2.0f/(right-left);
    result[1][1]=2.0f/(top-bottom);
    result[2][2]=1.0f/(1.0f-0.0f);//Far and Near
    result[3][3]=1.0f;

    return result;
}

bool point_in_rect(Vec2 point, Rect rect)
{
    return(point.x >= rect.pos.x &&
           point.x <= rect.pos.x+rect.size.x &&
           point.y >= rect.pos.y &&
           point.y <= rect.pos.y +rect.size.y);
}

bool point_in_rect(IVec2 point, IRect rect)
{
    return(point.x >= rect.pos.x &&
           point.x <= rect.pos.x+rect.size.x &&
           point.y >= rect.pos.y &&
           point.y <= rect.pos.y +rect.size.y);
}

bool rect_collision(IRect a, IRect b)
{
    return(a.pos.x<b.pos.x + b.size.x &&
           a.pos.x+a.size.x>b.pos.x &&
           a.pos.y<b.pos.y+b.size.y &&
           a.pos.y+a.size.y>b.pos.y);
}

//
//
//

double get_delta_time()
{
    //Only executed once when entering the function (static)
    static auto lastTime = std::chrono::steady_clock::now();
    auto currentTime = std::chrono::steady_clock::now();
    //seconds
    double delta = std::chrono::duration<double>(currentTime-lastTime).count();
    lastTime=currentTime;

    return delta;
}

//##################################################################################################
//                                       Wav File stuff
//##################################################################################################

WAVFile* load_wav(const char* path, BumpAllocator* bumpAllocator)
{
    int fileSize=0;
    WAVFile* wavFile=(WAVFile*)read_file(path,&fileSize,bumpAllocator);
    if(!wavFile)
    {
        SM_ASSERT(0, "Failed to load Wave File: %s", path);
        return {};
    }
    SM_ASSERT(wavFile->header.numChannels == NUM_CHANNELS, "we only support 2 channel for now");
    SM_ASSERT(wavFile->header.sampleRate == SAMPLE_RATE, "we only support 44100 sample rate for now");
    SM_ASSERT(memcmp(wavFile->header.dataChunkId, "data",4)==0, "WAV File not in proper format");

    return wavFile;
}