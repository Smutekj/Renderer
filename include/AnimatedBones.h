#pragma once

#include <array>

#include "GLTypeDefs.h"
#include "Color.h"
#include "Drawable.h"
#include "Batch.h"

struct AnimatedBoneRect : public Drawable<AnimatedBoneRect>
{
    using VertexType = SpriteVertexLayout;
    using InstanceType = AnimatedBoneRect;

    static BatchRegistry::BatchMaker makeBatchImpl()
    {
        VAOId layout;

        layout.instanced_attributes = {
            makeAttribute<int>(),   //! bone id
            makeAttribute<Color>(), //! fill color
            makeAttribute<Color>(), //! outline color
            makeAttribute<float>(), //! corner_radius
            makeAttribute<float>(), //! outline_width
            makeAttribute<Rectf>(), //! tex-rect
            makeAttribute<float>(), //! depth
        };

        layout.vertex_attirbutes = SpriteVertexLayout::getVertexAttributes();
        layout.vertex_size = SpriteVertexLayout::size;

        layout.instance_size = sizeof(AnimatedBoneRect);
        layout.max_vertex_buffer_count = 6; //! vertices are just a square
        layout.max_instance_count = 40000;

        auto vertex_data = SpriteVertexLayout::getVertexData();
        return [=]() -> std::unique_ptr<BatchI>
        { 
            auto p_batch = std::make_unique<DepthBatch<AnimatedBoneRect>>(vertex_data, layout);
            p_batch->m_depth_offset = offsetof(AnimatedBoneRect, depth);
            p_batch->m_instance_size = layout.instance_size ;
            return  std::move(p_batch); };
    }

    const auto &getInstance() const
    {
        return *this;
    }

    int bone_id;
    Color fill_color;
    Color outline_color;
    float corner_radius;
    float outline_width;
    Rectf tex_rect;
    float depth = std::numeric_limits<float>::infinity();
};