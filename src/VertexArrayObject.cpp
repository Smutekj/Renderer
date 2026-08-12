#include "VertexArrayObject.h"

VAOId makeVertexArrayVAO()
{
    VAOId layout;

    Vertex i;
    layout.vertex_attirbutes = {
        makeAttribute(i.pos),
        makeAttribute(i.color),
        makeAttribute(i.tex_coord),
        makeAttribute(i.depth)
    };

    layout.vertex_size = sizeof(Vertex);
    layout.instance_size = 0;
    layout.depth_offset = offsetof(Vertex, depth);
    layout.max_vertex_buffer_count = 1000000;
    layout.max_instance_count = 1;

    return layout;
}

VAOId makeSpriteVAO()
{
    VAOId layout;

    SpriteInstance i;
    layout.instanced_attributes = {
        makeAttribute(i.trans),
        makeAttribute(i.scale),
        makeAttribute(i.angle),
        makeAttribute(i.tex_coords),
        makeAttribute(i.tex_size),
        makeAttribute(i.color),
        makeAttribute(i.depth),
    };

    layout.vertex_attirbutes = {
        makeAttribute(utils::Vector2f{}),
        makeAttribute(utils::Vector2f{})};

    layout.vertex_size = 2 * sizeof(utils::Vector2f);
    layout.instance_size = sizeof(SpriteInstance);
    layout.depth_offset = offsetof(SpriteInstance, depth);

    layout.max_vertex_buffer_count = 6; //! vertices are just a square
    layout.max_instance_count = 60000;

    return layout;
}

VAOId makeTextVAO()
{
    VAOId layout;

    TextInstance i;
    layout.instanced_attributes = {
        makeAttribute(i.pos),
        makeAttribute(i.scale),
        makeAttribute(i.angle),
        makeAttribute(i.edge_color),
        makeAttribute(i.fill_color),
        makeAttribute(i.glow_color),
        makeAttribute(i.char_code),
        makeAttribute(i.start_time),
        makeAttribute(i.depth)
        };

    layout.vertex_attirbutes = {
        makeAttribute(utils::Vector2f{}),
        makeAttribute(utils::Vector2f{})};

    layout.vertex_size = 2 * sizeof(utils::Vector2f);
    layout.instance_size = sizeof(TextInstance);
    layout.depth_offset = offsetof(TextInstance, depth);

    layout.max_vertex_buffer_count = 6; //! vertices are just a square
    layout.max_instance_count = 40000;

    return layout;
}