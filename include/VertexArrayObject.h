#pragma once

#include <vector>

#include <glm/vec3.hpp>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include "GLTypeDefs.h"
#include "Vertex.h"
#include "Rect.h"
#include "IncludesGl.h"

//! \struct SpriteInstance
//! \brief contains data that gets into sprite shaders as attributes
struct SpriteInstance
{
    Vec2 trans = {0, 0};
    Vec2 scale = {1, 1};
    float angle = 0;
    Vec2 tex_coords = {0, 0};
    Vec2 tex_size = {0, 0};
    ColorByte color = {255, 255, 255, 255};
    float depth = -std::numeric_limits<float>::infinity();
};

//! \struct TextInstance
//! \brief data that get sent into text shaders
struct TextInstance
{
    utils::Vector2f pos = {0, 0};
    utils::Vector2f scale = {1, 1};
    float angle = 0.f;
    ColorByte edge_color = {0, 0, 0, 0};
    ColorByte fill_color = {1, 1, 1, 1};
    ColorByte glow_color = {0, 0, 0, 0};
    int char_code;
    float start_time = 0.f;
    float depth = -std::numeric_limits<float>::infinity();
};

struct AttributeId
{
    GLuint type_id;
    std::size_t count; //!< number of components
    std::size_t size;  //!< size on CPU in bytes
    bool is_normalized = false;

    bool operator==(const AttributeId &other) const noexcept
    {
        return type_id == other.type_id &&
               size == other.size;
    }
};

struct VAOId
{
    using AttributeList = std::vector<AttributeId>;

    AttributeList instanced_attributes;
    AttributeList vertex_attirbutes;

    std::size_t instance_size = 0;
    std::size_t depth_offset = 0;
    std::size_t vertex_size;

    std::size_t max_vertex_buffer_count;
    std::size_t max_instance_count;

    bool operator==(const VAOId &other) const noexcept
    {
        return instanced_attributes == other.instanced_attributes &&
               vertex_attirbutes == other.vertex_attirbutes;
    }
};

template <class T>
inline AttributeId makeAttribute()
{
    if constexpr (std::is_same_v<T, utils::Vector2f>)
    {
        return {.type_id = GL_FLOAT, .count = 2, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, int>)
    {
        return {.type_id = GL_INT, .count = 1, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, uint32_t>)
    {
        return {.type_id = GL_UNSIGNED_INT, .count = 1, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, ColorByte>)
    {
        return {.type_id = GL_UNSIGNED_BYTE, .count = 4, .size = sizeof(T), .is_normalized = true};
    }
    else if constexpr (std::is_same_v<T, Color>)
    {
        return {.type_id = GL_FLOAT, .count = 4, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, float>)
    {
        return {.type_id = GL_FLOAT, .count = 1, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, Rectf>)
    {
        return {.type_id = GL_FLOAT, .count = 4, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, glm::vec4>)
    {
        return {.type_id = GL_FLOAT, .count = 4, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, glm::vec3>)
    {
        return {.type_id = GL_FLOAT, .count = 3, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, glm::vec2>)
    {
        return {.type_id = GL_FLOAT, .count = 2, .size = sizeof(T), .is_normalized = false};
    }
    return {};
};

template <class T>
inline AttributeId makeAttribute(T var)
{
    if constexpr (std::is_same_v<T, utils::Vector2f>)
    {
        return {.type_id = GL_FLOAT, .count = 2, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, int>)
    {
        return {.type_id = GL_INT, .count = 1, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, ColorByte>)
    {
        return {.type_id = GL_UNSIGNED_BYTE, .count = 4, .size = sizeof(T), .is_normalized = true};
    }
    else if constexpr (std::is_same_v<T, Color>)
    {
        return {.type_id = GL_FLOAT, .count = 4, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, float>)
    {
        return {.type_id = GL_FLOAT, .count = 1, .size = sizeof(T), .is_normalized = false};
    }
    else if constexpr (std::is_same_v<T, Rectf>)
    {
        return {.type_id = GL_FLOAT, .count = 4, .size = sizeof(T), .is_normalized = false};
    }
    return {};
};

VAOId makeVertexArrayVAO();
VAOId makeSpriteVAO();
VAOId makeTextVAO();

class VertexArrayObject
{

public:
    ~VertexArrayObject();

    void init(VAOId layout,
              GLuint vertex_buffer_offset,
              GLuint vertex_buffer_handle
    );

    void init(VAOId layout,
              GLuint vertex_buffer_offset,
              GLuint vertex_buffer_handle,
              GLuint instance_buffer_offset,
              GLuint instance_buffer_handle);

        void bind() const;
        
    GLuint getHandle()const;

private:
    GLuint m_vao_handle = 0u;
};
