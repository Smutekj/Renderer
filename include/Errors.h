#pragma once

#include "GLTypeDefs.h"

//! \brief pops all pending OpenGL errors and prints them together with the call site
//! \returns always GL_NO_ERROR (the loop runs until the error queue is empty)
GLenum glCheckError_(const char *file, int line, const char *message = "");

//!  WebGL is super slow  with glCheckErrors
//! https://emscripten.org/docs/optimizing/Optimizing-WebGL.html

// #if defined(EMSCRIPTEN) || !defined(DEBUG)
// #define glCheckErrorMsg(x)
// #define glCheckError() []() {}
// #else
#ifdef DEBUG
#define glCheckErrorMsg(x) glCheckError_(__FILE__, __LINE__, x)
#define glCheckError() glCheckError_(__FILE__, __LINE__)
#else
#define glCheckErrorMsg(x)
#define glCheckError()
#endif
// #endif
