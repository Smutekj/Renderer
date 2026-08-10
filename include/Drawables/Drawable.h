#pragma once

#include <vector>

#include "GLTypeDefs.h"
#include "Utils/Vector2.h"
#include "Batch.h"

class Shader;

struct SpriteVertexLayout
{
    static constexpr std::size_t size = 2 * sizeof(utils::Vector2f);

    static constexpr float QUAD_VERTICES[6 * 4] = {
        -1, -1, 0, 0,
        -1, +1, 0, 1,
        +1, -1, 1, 0,
        +1, +1, 1, 1,
        +1, -1, 1, 0,
        -1, +1, 0, 1};

    static VAOId::AttributeList getVertexAttributes()
    {
        return {
            makeAttribute<utils::Vector2f>(), // pos
            makeAttribute<utils::Vector2f>()  // tex_coord
        };
    }

    static std::vector<std::byte> getVertexData()
    {
        std::vector<std::byte> data;
        const auto *begin = reinterpret_cast<const std::byte *>(QUAD_VERTICES);
        const auto *end = begin + sizeof(QUAD_VERTICES);
        data.insert(data.end(), begin, end);
        return data;
    }
};

using DrawableId = std::size_t;
constexpr std::size_t NULL_DRAWABLE_ID = std::numeric_limits<std::size_t>::max();
extern DrawableId g_global_drawable_id;

template <class Derived>
struct Drawable 
{
    //! explicitely instantiate the batch
    using BatchType = DepthBatch<Derived>;
    
    inline static std::size_t ID = NULL_DRAWABLE_ID; 

    static BatchRegistry::BatchMaker makeBatch()
    {
        return Derived::makeBatchImpl();
    }

    const Derived &getInstance() const
    {
        return static_cast<const Derived &>(*this);
    }

    inline static ShaderProgram *p_default_shader = nullptr;
};
