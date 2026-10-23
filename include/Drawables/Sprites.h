#pragma once

#include <array>

#include "GLTypeDefs.h"
#include "Color.h"
#include "Drawable.h"
#include "Batch.h"

struct AnimatedSpritex : public Drawable<AnimatedSpritex>
{
    using VertexType = SpriteVertexLayout;
    using InstanceType = AnimatedSpritex;

    static BatchRegistry::BatchMaker makeBatchImpl()
    {
        VAOId layout;

        layout.instanced_attributes = {
            makeAttribute<utils::Vector2f>(), //! pos
            makeAttribute<utils::Vector2f>(), //! scale
            makeAttribute<float>(),           //! angle
            makeAttribute<utils::Vector2f>(), //! tex_pos
            makeAttribute<utils::Vector2f>(), //! tex_size
            makeAttribute<ColorByte>(),       //! color
            makeAttribute<float>(),           //! time
            makeAttribute<float>(),           //! lifetime
            makeAttribute<float>(),           //! brightness
            makeAttribute<float>(),           //! depth
        };

        layout.vertex_attirbutes = SpriteVertexLayout::getVertexAttributes();
        layout.vertex_size = SpriteVertexLayout::size;
        layout.depth_offset = offsetof(AnimatedSpritex, depth);

        layout.instance_size = sizeof(AnimatedSpritex);
        layout.max_vertex_buffer_count = 6; //! vertices are just a square
        layout.max_instance_count = 40000;  //! wtf???

        auto vertex_data = SpriteVertexLayout::getVertexData();
        return [=]() -> std::unique_ptr<BatchI>
        { 
            auto p_batch = std::make_unique<DepthBatch<AnimatedSpritex>>(vertex_data, layout);
            p_batch->m_depth_offset = offsetof(AnimatedSpritex, depth);
            p_batch->m_instance_size = layout.instance_size; 
            return  std::move(p_batch); };
    }

    const AnimatedSpritex &getInstance() const
    {
        return *this;
    }

    utils::Vector2f pos = {0.f, 0.f};
    utils::Vector2f scale = {1.f, 1.f};
    float angle = 0.f;
    utils::Vector2f tex_coord = {0.f, 0.f};
    utils::Vector2f tex_size = {1.f, 1.f};
    ColorByte color;
    float time = 0.f;
    float duration = 1.f;
    float brightness = 1.f;
    float depth = -std::numeric_limits<float>::infinity();
};

struct SpriteDrawable : public Drawable<SpriteDrawable>
{
    using VertexType = SpriteVertexLayout;
    using InstanceType = SpriteDrawable;

    float getAspect() const
    {
        return tex_size.y / tex_size.x;
    }

    static BatchRegistry::BatchMaker makeBatchImpl()
    {
        VAOId layout;

        SpriteDrawable i;
        layout.instanced_attributes = {
            makeAttribute(i.trans),
            makeAttribute(i.scale),
            makeAttribute(i.angle),
            makeAttribute(i.tex_coords),
            makeAttribute(i.tex_size),
            makeAttribute(i.color),
            makeAttribute(i.depth)};

        layout.vertex_attirbutes = {
            makeAttribute(utils::Vector2f{}),
            makeAttribute(utils::Vector2f{})};

        layout.max_instance_count = 30000;

        layout.max_vertex_buffer_count = 6; //! vertices are just a square
        layout.instance_size = sizeof(SpriteDrawable);
        layout.depth_offset = offsetof(SpriteDrawable, depth);

        layout.vertex_attirbutes = SpriteVertexLayout::getVertexAttributes();
        layout.vertex_size = SpriteVertexLayout::size;

        auto vertex_data = SpriteVertexLayout::getVertexData();
        return [=]()
        { return std::make_unique<DepthBatch<SpriteDrawable>>(vertex_data, layout); };
    }

    Vec2 trans = {0, 0};
    Vec2 scale = {1, 1};
    float angle = 0;
    Vec2 tex_coords = {0, 0};
    Vec2 tex_size = {1, 1};
    Color color = {1, 1, 1, 1};
    float depth = -std::numeric_limits<float>::infinity();
};