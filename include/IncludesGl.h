#pragma once

#if defined(EMSCRIPTEN)
#include <emscripten.h>
#include <SDL.h>
#include <SDL_opengles2.h>
#include <GLES3/gl3platform.h>
#include <GLES3/gl3.h>
#ifndef GLES
    #define GLES
#endif

#elif  defined(ANDROID)
#include <glad/gles2.h>
#include <SDL2/SDL.h>

#ifndef GLES
    #define GLES
#endif

#else
#include <glad/glad.h>
#ifdef GLES
    #undef GLES
#endif

#endif

#include <vector>
#include <array>
#include <numeric>
#include <iostream>

#include "Errors.h"

void inline bindVertexAttributes(GLuint buffer, std::vector<int> sizes)
{
    for (GLuint i = 0; i < sizes.size(); ++i)
    {
        glDisableVertexAttribArray(i);
    }
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glCheckError();
    int offset = 0;
    auto total_size = std::accumulate(sizes.begin(), sizes.end(), 0);
    for (GLuint i = 0; i < sizes.size(); ++i)
    {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, sizes.at(i), GL_FLOAT, GL_FALSE,
                              total_size * sizeof(float), (void *)(offset * sizeof(float)));
        glVertexAttribDivisor(i, 0);
        glCheckError();
        offset += sizes.at(i);
    }
}

//! helper macro for pushing debug info
#ifdef DEBUG
#define PUSH_DEBUG_LITERAL_GL(id, msg) glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, id, sizeof(msg), msg);
#define POP_DEBUG_GL() glPopDebugGroup();
#else
#define PUSH_DEBUG_LITERAL_GL(id, msg)
#define POP_DEBUG_GL()
#endif