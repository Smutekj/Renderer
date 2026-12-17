#include "Buffer.h"

#include <cassert>

#include "IncludesGl.h"
#include "Errors.h"

GLint getGlCode(GlBufferType type)
{
    switch (type)
    {
    case GlBufferType::SSBO:
        return GL_SHADER_STORAGE_BUFFER;
    case GlBufferType::UBO:
        return GL_UNIFORM_BUFFER;
    case GlBufferType::VBO:
        return GL_ARRAY_BUFFER;
    case GlBufferType::IndirectCompute:
        return GL_DISPATCH_INDIRECT_BUFFER;
    case GlBufferType::IndirectDraw:
        return GL_DRAW_INDIRECT_BUFFER;
    default:
        return 0;
    }
}

GlBuffer::~GlBuffer()
{
    if (m_handle != 0)
    {
        glDeleteBuffers(1, &m_handle);
    }
}

void GlBuffer::initialize(GlBufferType type, std::size_t max_size, const void* data)
{
    if (m_handle == 0)
    {
        glCreateBuffers(1, &m_handle);
    }
    m_size = max_size;
    m_type = type;

    GLint gl_type = getGlCode(type);
    glBindBuffer(gl_type, m_handle);
    glBufferData(gl_type, m_size, data, GL_STREAM_DRAW);
    glBindBuffer(gl_type, 0);
    
    if(data == nullptr)
    {
        //! clear the buffer if we do not initailzie it with own values
        uint8_t zero = 0;
        glClearNamedBufferData(m_handle, GL_R8UI, GL_RED_INTEGER, GL_UNSIGNED_BYTE, &zero);
    }
    
}

void GlBuffer::setData(std::size_t bytes_size, const void *data, std::size_t offset)
{
    GLint gl_type = getGlCode(m_type);

    assert(offset + bytes_size <= m_size);
    // glBindBuffer(gl_type, m_handle);
    glNamedBufferSubData(m_handle, offset, bytes_size, data);
    // glBindBuffer(gl_type, 0);
}

void GlBuffer::bind(GLuint binding)
{
    glBindBufferBase(getGlCode(m_type), binding, m_handle);
    m_binding = binding;
}

void GlBuffer::bind()
{
    glBindBuffer(getGlCode(m_type), m_handle);
    glCheckError();
    m_binding = 0;
}

void GlBuffer::bind(GlBufferType type)
{
    glBindBuffer(getGlCode(type), m_handle);
    glCheckError();
    m_binding = 0;
}

void GlBuffer::bind(GlBufferType type, GLuint binding) 
{
    glBindBufferBase(getGlCode(type), binding, m_handle);
}

void GlBuffer::unbind()
{
    glBindBufferBase(getGlCode(m_type), m_binding, 0);
}

void GlBuffer::release()
{
    if (m_handle != 0)
    {
        glDeleteBuffers(1, &m_handle);
        m_handle = 0;
        m_size = 0;
    }
}

GLuint GlBuffer::getHandle() const
{
    return m_handle;
}

std::size_t GlBuffer::size() const
{
    return m_size;
}

void swapBuffers(GlBuffer &b1, GlBuffer &b2)
{
    std::swap(b1.m_handle, b2.m_handle);
    std::swap(b1.m_binding, b2.m_binding);
}
