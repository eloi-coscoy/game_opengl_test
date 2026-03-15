#include "elowaaahlib.h"
#include "gl_renderer.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"


//##################################################################################################
//                                       OpenGL Constants
//##################################################################################################
const char* TEXTURE_PATH ="assets/textures/TEXTURE_ATLAS.png";

//##################################################################################################
//                                       OpenGL Structs
//##################################################################################################

//##################################################################################################
//                                       OpenGL Globals
//##################################################################################################
GLContext glContext;

//##################################################################################################
//                                       OpenGL Functions
//##################################################################################################

static void APIENTRY gl_debug_callback(GLenum source, GLenum type, GLuint id, GLenum severity,
                                        GLsizei length, const GLchar* message, const void* user)
{
    if(severity == GL_DEBUG_SEVERITY_LOW ||
       severity == GL_DEBUG_SEVERITY_MEDIUM ||
       severity == GL_DEBUG_SEVERITY_HIGH
       )
    {
        SM_ASSERT(false, "OpenGL Error: %s", message);
    }else
    {
        SM_TRACE((char*)message);
    }
}

bool gl_init(BumpAllocator* transientStorage)
{
    load_gl_functions();

    glDebugMessageCallback(&gl_debug_callback, nullptr);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glEnable(GL_DEBUG_OUTPUT);

    GLuint vertShaderID= gl_create_shader(GL_VERTEX_SHADER, "assets/shaders/quad.vert", transientStorage);
    GLuint fragShaderID= gl_create_shader(GL_FRAGMENT_SHADER,"assets/shaders/quad.frag", transientStorage);

    if(!vertShaderID || !fragShaderID)
    {
        SM_ASSERT(false, "Failed to create Shaders");
        return false;
    }

    long long timeStampVert = get_timestamp("assets/shaders/quad.vert");
    long long timeStampFrag = get_timestamp( "assets/shaders/quad.frag");

    glContext.shaderTimestamp= max(timeStampFrag,timeStampVert);

    glContext.programID= glCreateProgram();
    glAttachShader(glContext.programID,vertShaderID);
    glAttachShader(glContext.programID,fragShaderID);
    glLinkProgram(glContext.programID);

    glDetachShader(glContext.programID, vertShaderID);
    glDetachShader(glContext.programID, fragShaderID);
    glDeleteShader(vertShaderID);
    glDeleteShader(fragShaderID);

    //This has to be done, otherwise OpenGL will not draw anything
    GLuint VAO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    //Texture loading using STBI
    {
        int width,height,channels;
        char* data = (char*)stbi_load(TEXTURE_PATH,&width,&height,&channels,4);
        if(!data)
        {
            SM_ASSERT(false, "Failed to load textures");
            return false;
        }

        glGenTextures(1, &glContext.textureID);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, glContext.textureID);

        //set the texture wrapping/filtering options (on the currently bound texture object)
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        // This setting only matters when using the GLSL texture() function
        //When you use texelFetch() this settings has no effect,
        //because texelFetch is designe this purpose
        // See: https://interactiveimmersive.io/blog/glsl/glsl-data-tricks/
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,width,height,
                     0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glContext.textureTimestamp = get_timestamp(TEXTURE_PATH);


        stbi_image_free(data);
    }

    //Transform Storage Buffer
    {
        glGenBuffers(1,&glContext.transformSBOID);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER,0, glContext.transformSBOID);
        glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(Transform)*1000,//1000 est le max d'elements
                     &(renderData->transforms[0]), GL_DYNAMIC_DRAW);
    }

    //Uniforms
    {
        glContext.screenSizeID=glGetUniformLocation(glContext.programID,"screenSize");
        glContext.orthoProjectionID=glGetUniformLocation(glContext.programID,"orthoProjection");
    }

    //sRGB output (even if input textuure is non-sRGB -> don't rely on texture used)
    //Your font is not using sRGB, for exaple (not that it matters there, because no actual color is sampled from it)
    //But this could prevent some future bug when you start mixing different types of textures
    //Of course, you still need to correctly set the image source format when using glTexImage2D()
    glEnable(GL_FRAMEBUFFER_SRGB);
    glDisable(0x809D); //disable multisampling
    //all of this because we wan't our shader to works with linear color and our eyes are not so we have put it back on rendering


    // Depth Testing
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_GREATER);

    glUseProgram(glContext.programID);

    return true;
}

GLuint gl_create_shader(int shaderType, char* shaderPath, BumpAllocator* transientStorage)
{
    int fileSize = 0;
    char* vertShader = read_file(shaderPath, &fileSize, transientStorage);
    printf("vertShader:%s\n", vertShader);
    if(!vertShader)
    {
        SM_ASSERT(false, "Failed to load shader: %s", shaderPath);
        return 0;
    }

    GLuint shaderID = glCreateShader(shaderType);
    glShaderSource(shaderID, 1, &vertShader, 0);
    glCompileShader(shaderID);

    //Test if Shader compile succesfully
    {
        int success;
        char shaderLog[2048]={};

        glGetShaderiv(shaderID,GL_COMPILE_STATUS, &success);
        if(!success)
        {
            glGetShaderInfoLog(shaderID,2048,0,shaderLog);
            SM_ASSERT(false, "Failed to compile %s Shader",shaderPath);
            return 0;
        }
    }
    return shaderID;

}

void gl_render(BumpAllocator* transientStorage)
{
    //Texture Hot Reloading
    {
        long long currentTimestamp= get_timestamp(TEXTURE_PATH);
        if(currentTimestamp>glContext.textureTimestamp)
        {
            glActiveTexture(GL_TEXTURE0);
            int width, height, nChannels;
            char* data = (char*)stbi_load(TEXTURE_PATH, &width,&height,&nChannels,4);
            if(data)
            {
                glContext.textureTimestamp=currentTimestamp;
                glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, width,height,0,GL_RGBA, GL_UNSIGNED_BYTE, data);
                stbi_image_free(data);
            }
        }
    }
    //Shader Hot Reloading
    {
        long long timeStampVert=get_timestamp("assets/shaders/quad.vert");
        long long timeStampFrag=get_timestamp("assets/shaders/quad.frag");
        if(timeStampVert>glContext.shaderTimestamp ||
            timeStampFrag>glContext.shaderTimestamp)
        {
            GLuint vertShaderID=gl_create_shader(GL_VERTEX_SHADER,"assets/shaders/quad.vert", transientStorage);
            GLuint fragShaderID=gl_create_shader(GL_FRAGMENT_SHADER,"assets/shaders/quad.frag", transientStorage);

            if(!vertShaderID||!fragShaderID)
            {
                SM_ASSERT(false, "Failed to create Shaders");
                return;
            }
            glAttachShader(glContext.programID,vertShaderID);
            glAttachShader(glContext.programID,fragShaderID);
            glLinkProgram(glContext.programID);

            glDetachShader(glContext.programID, vertShaderID);
            glDetachShader(glContext.programID, fragShaderID);
            glDeleteShader(vertShaderID);
            glDeleteShader(fragShaderID);

            glContext.shaderTimestamp= max(timeStampFrag,timeStampVert);

        }
    }


    glClearColor(0.0f / 100.0f, 255.0f / 255.0f, 111.0f / 255.0f, 1.0f);
    glClearDepth(0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glViewport(0,0,input->screenSize.x,input->screenSize.y);

    //Copy Screen size to the GPU
    Vec2 screenSize = {(float)input->screenSize.x,(float)input->screenSize.y};
    glUniform2fv(glContext.screenSizeID,1,&screenSize.x);

    //Orthographic Projection
    OrthograpicCamera2D camera = renderData->gameCamera;
    Mat4 orthoProjection = orthographic_projection(camera.position.x-camera.dimensions.x/2.0f,
                                                   camera.position.x+camera.dimensions.x/2.0f,
                                                   camera.position.y-camera.dimensions.y/2.0f,
                                                   camera.position.y+camera.dimensions.y/2.0f);
    glUniformMatrix4fv(glContext.orthoProjectionID,1,GL_FALSE,&orthoProjection.ax);

    //Opaque Objects
    {

        glBufferSubData(GL_SHADER_STORAGE_BUFFER,0,sizeof(Transform)*renderData->transforms.size(),
                        &(renderData->transforms[0]));
                        

        glDrawArraysInstanced(GL_TRIANGLES,0,6,renderData->transforms.size());

        //Reset for the next Frame
        renderData->transforms.clear();
    }
    
}

void load_gl_functions()
{
  // Load OpenGL Functions from the Operating System / Graphics Card
  glCreateProgram_ptr = (PFNGLCREATEPROGRAMPROC)platform_load_gl_function("glCreateProgram");
  glDeleteTextures_ptr = (PFNGLDELETETEXTURESPROC)platform_load_gl_function("glDeleteTextures");
  glGenTextures_ptr = (PFNGLGENTEXTURESPROC)platform_load_gl_function("glGenTextures");
  glBindTexture_ptr = (PFNGLBINDTEXTUREPROC)platform_load_gl_function("glBindTexture");
  glDrawArrays_ptr = (PFNGLDRAWARRAYSPROC)platform_load_gl_function("glDrawArrays");
  glCreateShader_ptr = (PFNGLCREATESHADERPROC) platform_load_gl_function("glCreateShader");
  glGetUniformLocation_ptr = (PFNGLGETUNIFORMLOCATIONPROC) platform_load_gl_function("glGetUniformLocation");
  glUniform1f_ptr = (PFNGLUNIFORM1FPROC) platform_load_gl_function("glUniform1f");
  glUniform2fv_ptr = (PFNGLUNIFORM2FVPROC) platform_load_gl_function("glUniform2fv");
  glUniform3fv_ptr = (PFNGLUNIFORM3FVPROC) platform_load_gl_function("glUniform3fv");
  glUniform1i_ptr = (PFNGLUNIFORM1IPROC) platform_load_gl_function("glUniform1i");
  glUniformMatrix4fv_ptr = (PFNGLUNIFORMMATRIX4FVPROC) platform_load_gl_function("glUniformMatrix4fv");
  glVertexAttribDivisor_ptr = (PFNGLVERTEXATTRIBDIVISORPROC) platform_load_gl_function("glVertexAttribDivisor");
  glActiveTexture_ptr = (PFNGLACTIVETEXTUREPROC) platform_load_gl_function("glActiveTexture");
  glBufferSubData_ptr = (PFNGLBUFFERSUBDATAPROC) platform_load_gl_function("glBufferSubData");
  glDrawArraysInstanced_ptr = (PFNGLDRAWARRAYSINSTANCEDPROC) platform_load_gl_function("glDrawArraysInstanced");
  glBindFramebuffer_ptr = (PFNGLBINDFRAMEBUFFERPROC) platform_load_gl_function("glBindFramebuffer");
  glCheckFramebufferStatus_ptr = (PFNGLCHECKFRAMEBUFFERSTATUSPROC) platform_load_gl_function("glCheckFramebufferStatus");
  glGenFramebuffers_ptr = (PFNGLGENFRAMEBUFFERSPROC) platform_load_gl_function("glGenFramebuffers");
  glFramebufferTexture2D_ptr = (PFNGLFRAMEBUFFERTEXTURE2DPROC) platform_load_gl_function("glFramebufferTexture2D");
  glDrawBuffers_ptr = (PFNGLDRAWBUFFERSPROC) platform_load_gl_function("glDrawBuffers");
  glDeleteFramebuffers_ptr = (PFNGLDELETEFRAMEBUFFERSPROC) platform_load_gl_function("glDeleteFramebuffers");
  glBlendFunci_ptr = (PFNGLBLENDFUNCIPROC) platform_load_gl_function("glBlendFunci");
  glBlendEquation_ptr = (PFNGLBLENDEQUATIONPROC) platform_load_gl_function("glBlendEquation");
  glClearBufferfv_ptr = (PFNGLCLEARBUFFERFVPROC) platform_load_gl_function("glClearBufferfv");
  glShaderSource_ptr = (PFNGLSHADERSOURCEPROC) platform_load_gl_function("glShaderSource");
  glCompileShader_ptr = (PFNGLCOMPILESHADERPROC) platform_load_gl_function("glCompileShader");
  glGetShaderiv_ptr = (PFNGLGETSHADERIVPROC) platform_load_gl_function("glGetShaderiv");
  glGetShaderInfoLog_ptr = (PFNGLGETSHADERINFOLOGPROC) platform_load_gl_function("glGetShaderInfoLog");
  glAttachShader_ptr = (PFNGLATTACHSHADERPROC) platform_load_gl_function("glAttachShader");
  glLinkProgram_ptr = (PFNGLLINKPROGRAMPROC) platform_load_gl_function("glLinkProgram");
  glValidateProgram_ptr = (PFNGLVALIDATEPROGRAMPROC) platform_load_gl_function("glValidateProgram");
  glGetProgramiv_ptr = (PFNGLGETPROGRAMIVPROC) platform_load_gl_function("glGetProgramiv");
  glGetProgramInfoLog_ptr = (PFNGLGETPROGRAMINFOLOGPROC) platform_load_gl_function("glGetProgramInfoLog");
  glGenBuffers_ptr = (PFNGLGENBUFFERSPROC) platform_load_gl_function("glGenBuffers");
  glGenVertexArrays_ptr = (PFNGLGENVERTEXARRAYSPROC) platform_load_gl_function("glGenVertexArrays");
  glGetAttribLocation_ptr = (PFNGLGETATTRIBLOCATIONPROC) platform_load_gl_function("glGetAttribLocation");
  glBindVertexArray_ptr = (PFNGLBINDVERTEXARRAYPROC) platform_load_gl_function("glBindVertexArray");
  glEnableVertexAttribArray_ptr = (PFNGLENABLEVERTEXATTRIBARRAYPROC) platform_load_gl_function("glEnableVertexAttribArray");
  glVertexAttribPointer_ptr = (PFNGLVERTEXATTRIBPOINTERPROC) platform_load_gl_function("glVertexAttribPointer");
  glBindBuffer_ptr = (PFNGLBINDBUFFERPROC) platform_load_gl_function("glBindBuffer");
  glBindBufferBase_ptr = (PFNGLBINDBUFFERBASEPROC) platform_load_gl_function("glBindBufferBase");
  glBufferData_ptr = (PFNGLBUFFERDATAPROC) platform_load_gl_function("glBufferData");
  glGetVertexAttribPointerv_ptr = (PFNGLGETVERTEXATTRIBPOINTERVPROC) platform_load_gl_function("glGetVertexAttribPointerv");
  glUseProgram_ptr = (PFNGLUSEPROGRAMPROC) platform_load_gl_function("glUseProgram");
  glDeleteVertexArrays_ptr = (PFNGLDELETEVERTEXARRAYSPROC) platform_load_gl_function("glDeleteVertexArrays");
  glDeleteBuffers_ptr = (PFNGLDELETEBUFFERSPROC) platform_load_gl_function("glDeleteBuffers");
  glDeleteProgram_ptr = (PFNGLDELETEPROGRAMPROC) platform_load_gl_function("glDeleteProgram");
  glDetachShader_ptr = (PFNGLDETACHSHADERPROC) platform_load_gl_function("glDetachShader");
  glDeleteShader_ptr = (PFNGLDELETESHADERPROC) platform_load_gl_function("glDeleteShader");
  glDrawElementsInstanced_ptr = (PFNGLDRAWELEMENTSINSTANCEDPROC) platform_load_gl_function("glDrawElementsInstanced");
  glGenerateMipmap_ptr = (PFNGLGENERATEMIPMAPPROC) platform_load_gl_function("glGenerateMipmap");
  glDebugMessageCallback_ptr = (PFNGLDEBUGMESSAGECALLBACKPROC)platform_load_gl_function("glDebugMessageCallback");
}
 
// #############################################################################
//                           OpenGL Function Wrappers
// #############################################################################
GLAPI GLuint APIENTRY glCreateProgram (void)
{
  return glCreateProgram_ptr();
}
 
GLAPI void APIENTRY glDeleteTextures (GLsizei n, const GLuint *textures)
{
  glDeleteTextures_ptr(n, textures);
}
 
GLAPI void APIENTRY glGenTextures (GLsizei n, GLuint *textures)
{
  glGenTextures_ptr(n, textures);
}
 
GLAPI void APIENTRY glBindTexture (GLenum target, GLuint texture)
{
  glBindTexture_ptr(target, texture);
}
 
void glDrawArrays(GLenum mode, GLint first, GLsizei count)
{
    glDrawArrays_ptr(mode, first, count);
}
 
GLuint glCreateShader(GLenum shaderType)
{
    return glCreateShader_ptr(shaderType);
}
 
GLint glGetUniformLocation(GLuint program, const GLchar* name)
{
    return glGetUniformLocation_ptr(program, name);
}
 
void glUniform1f(GLint location, GLfloat v0)
{
    glUniform1f_ptr(location, v0);
}
 
void glUniform2fv(GLint location, GLsizei count, const GLfloat* value)
{
    glUniform2fv_ptr(location, count, value);
}
 
void glUniform3fv(GLint location, GLsizei count, const GLfloat* value)
{
    glUniform3fv_ptr(location, count, value);
}
 
void glUniform1i(GLint location, GLint v0)
{
    glUniform1i_ptr(location, v0);
}
 
void glUniformMatrix4fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value)
{
    glUniformMatrix4fv_ptr(location, count, transpose, value);
}
 
void glVertexAttribDivisor(GLuint index, GLuint divisor)
{
    glVertexAttribDivisor_ptr(index, divisor);
}
 
void glActiveTexture(GLenum texture)
{
    glActiveTexture_ptr(texture);
}
 
void glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void* data)
{
    glBufferSubData_ptr(target, offset, size, data);
}
 
void glDrawArraysInstanced(GLenum mode, GLint first, GLsizei count, GLsizei instanceCount)
{
    glDrawArraysInstanced_ptr(mode, first, count, instanceCount);
}
 
void glBindFramebuffer(GLenum target, GLuint framebuffer)
{
    glBindFramebuffer_ptr(target, framebuffer);
}
 
GLenum glCheckFramebufferStatus(GLenum target)
{
    return glCheckFramebufferStatus_ptr(target);
}
 
void glGenFramebuffers(GLsizei n, GLuint* framebuffers)
{
    glGenFramebuffers_ptr(n, framebuffers);
}
 
void glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)
{
    glFramebufferTexture2D_ptr(target, attachment, textarget, texture, level);
}
 
void glDrawBuffers(GLsizei n, const GLenum* bufs)
{
    glDrawBuffers_ptr(n, bufs);
}
 
void glDeleteFramebuffers(GLsizei n, const GLuint* framebuffers)
{
    glDeleteFramebuffers_ptr(n, framebuffers);
}
 
void glBlendFunci(GLuint buf, GLenum src, GLenum dst)
{
    glBlendFunci_ptr(buf, src, dst);
}
 
void glBlendEquation(GLenum mode)
{
    glBlendEquation_ptr(mode);
}
 
void glClearBufferfv(GLenum buffer, GLint drawbuffer, const GLfloat* value)
{
    glClearBufferfv_ptr(buffer, drawbuffer, value);
}
 
void glShaderSource(GLuint shader, GLsizei count, const GLchar* const* strings, const GLint* lengths)
{
    glShaderSource_ptr(shader, count, strings, lengths);
}
 
void glCompileShader(GLuint shader)
{
    glCompileShader_ptr(shader);
}
 
void glGetShaderiv(GLuint shader, GLenum pname, GLint* params)
{
    glGetShaderiv_ptr(shader, pname, params);
}
 
void glGetShaderInfoLog(GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog)
{
    glGetShaderInfoLog_ptr(shader, bufSize, length, infoLog);
}
 
void glAttachShader(GLuint program, GLuint shader)
{
    glAttachShader_ptr(program, shader);
}
 
void glLinkProgram(GLuint program)
{
    glLinkProgram_ptr(program);
}
 
void glValidateProgram(GLuint program)
{
    glValidateProgram_ptr(program);
}
 
void glGetProgramiv(GLuint program, GLenum pname, GLint* params)
{
    glGetProgramiv_ptr(program, pname, params);
}
 
void glGetProgramInfoLog(GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog)
{
    glGetProgramInfoLog_ptr(program, bufSize, length, infoLog);
}
 
void glGenBuffers(GLsizei n, GLuint* buffers)
{
    glGenBuffers_ptr(n, buffers);
}
 
void glGenVertexArrays(GLsizei n, GLuint* arrays)
{
    glGenVertexArrays_ptr(n, arrays);
}
 
GLint glGetAttribLocation(GLuint program, const GLchar* name)
{
    return glGetAttribLocation_ptr(program, name);
}
 
void glBindVertexArray(GLuint array)
{
    glBindVertexArray_ptr(array);
}
 
void glEnableVertexAttribArray(GLuint index)
{
    glEnableVertexAttribArray_ptr(index);
}
 
void glVertexAttribPointer(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer)
{
    glVertexAttribPointer_ptr(index, size, type, normalized, stride, pointer);
}
 
void glBindBuffer(GLenum target, GLuint buffer)
{
    glBindBuffer_ptr(target, buffer);
}
 
void glBindBufferBase(GLenum target, GLuint index, GLuint buffer)
{
    glBindBufferBase_ptr(target, index, buffer);
}
 
void glBufferData(GLenum target, GLsizeiptr size, const void* data, GLenum usage)
{
    glBufferData_ptr(target, size, data, usage);
}
 
void glGetVertexAttribPointerv(GLuint index, GLenum pname, void** pointer)
{
    glGetVertexAttribPointerv_ptr(index, pname, pointer);
}
 
void glUseProgram(GLuint program)
{
    glUseProgram_ptr(program);
}
 
void glDeleteVertexArrays(GLsizei n, const GLuint* arrays)
{
    glDeleteVertexArrays_ptr(n, arrays);
}
 
void glDeleteBuffers(GLsizei n, const GLuint* buffers)
{
    glDeleteBuffers_ptr(n, buffers);
}
 
void glDeleteProgram(GLuint program)
{
    glDeleteProgram_ptr(program);
}
 
void glDetachShader (GLuint program, GLuint shader)
{
    glDetachShader_ptr(program, shader);
}
 
void glDeleteShader(GLuint shader)
{
    glDeleteShader_ptr(shader);
}
 
void glDrawElementsInstanced(GLenum mode, GLsizei count, GLenum type, const void* indices, GLsizei instancecount)
{
    glDrawElementsInstanced_ptr(mode, count, type, indices, instancecount);
}
 
void glGenerateMipmap(GLenum target)
{
    glGenerateMipmap_ptr(target);
}
 
void glDebugMessageCallback (GLDEBUGPROC callback, const void *userParam)
{
  glDebugMessageCallback_ptr(callback, userParam);
}