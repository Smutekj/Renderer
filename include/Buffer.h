#pragma once

#include "GLTypeDefs.h"

enum class GlBufferType
{
    SSBO,
    UBO,
    VBO,
    IndirectDraw,
    IndirectCompute
};

class GlBuffer;
void swapBuffers(GlBuffer &b1, GlBuffer &b2);

class GlBuffer
{
    friend void swapBuffers(GlBuffer &b1, GlBuffer &b2);

public:
    GlBuffer() = default;
    ~GlBuffer();

    void initialize(GlBufferType type, std::size_t max_size, const void* data = nullptr);
    void setData(std::size_t bytes_size, const void *data, std::size_t offset);

    void bind(GLuint binding);
    void bind(GlBufferType type, GLuint binding);
    void bind(GlBufferType type);
    void bind();
    void unbind();
    void release();
    
    std::size_t size()const;

    GLuint getHandle() const;

private:
    GLuint m_binding;

    GLuint m_handle = 0;
    std::size_t m_size = 0; //! in bytes

    GlBufferType m_type;
};
