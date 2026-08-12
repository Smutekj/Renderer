#pragma once

#include <array>

#include "GLTypeDefs.h"
#include "Color.h"
#include "Drawable.h"
#include "Batch.h"

struct RoundedRectVertexLayout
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


struct BlurredRect : public Drawable<BlurredRect>
{
    using VertexType = SpriteVertexLayout;
    using InstanceType = BlurredRect;

    static BatchRegistry::BatchMaker makeBatchImpl()
    {
        VAOId layout;

        layout.instanced_attributes = {
            makeAttribute<utils::Vector2f>(), //! translation
            makeAttribute<utils::Vector2f>(), //! scale
            makeAttribute<float>(),           //! rotation
            makeAttribute<Color>(),           //! fill color
            makeAttribute<Color>(),           //! outline color
            makeAttribute<float>(),           //! corenr_radius
            makeAttribute<float>(),           //! outline_width
            makeAttribute<float>(),           //! blur
            makeAttribute<float>(),           //! depth
        };

        layout.vertex_attirbutes = SpriteVertexLayout::getVertexAttributes();
        layout.vertex_size = SpriteVertexLayout::size;
        layout.depth_offset = offsetof(BlurredRect, depth);

        layout.instance_size = sizeof(BlurredRect);
        layout.max_vertex_buffer_count = 6; //! vertices are just a square
        layout.max_instance_count = 40000;

        auto vertex_data = SpriteVertexLayout::getVertexData();
        return [=]() -> std::unique_ptr<BatchI>
        { 
            auto p_batch = std::make_unique<DepthBatch<BlurredRect>>(vertex_data, layout);
            p_batch->m_depth_offset = offsetof(BlurredRect, depth);
            p_batch->m_instance_size = layout.instance_size ;
            return  std::move(p_batch); };
    }

    const BlurredRect &getInstance() const
    {
        return *this;
    }

    utils::Vector2f pos;
    utils::Vector2f scale = {1.f, 1.f};
    float angle = 0.f;
    Color fill_color;
    Color outline_color;
    float corner_radius = 0.2f;
    float outline_width = 0.f;
    float blur = 0.f;
    float depth = -std::numeric_limits<float>::infinity();
};