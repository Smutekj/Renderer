#include "VertexArrayObject.h"

#include "Errors.h"

VAOId makeVertexArrayVAO()
{
    VAOId layout;

    Vertex i;
    layout.vertex_attirbutes = {
        makeAttribute(i.pos),
        makeAttribute(i.color),
        makeAttribute(i.tex_coord),
        makeAttribute(i.depth)};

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
        makeAttribute(i.depth)};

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

VertexArrayObject::~VertexArrayObject()
{
    if (m_vao_handle != 0u)
    {
        glDeleteVertexArrays(1, &m_vao_handle);
    }
}
void VertexArrayObject::init(VAOId layout,
                             GLuint vertex_buffer_offset,
                             GLuint vertex_buffer_handle)
{
    init(layout, vertex_buffer_offset, vertex_buffer_handle, 0, 0);
}

void VertexArrayObject::init(VAOId layout,
                             GLuint vertex_buffer_offset,
                             GLuint vertex_buffer_handle,
                             GLuint instance_buffer_offset,
                             GLuint instance_buffer_handle)
{
    glCreateVertexArrays(1, &m_vao_handle);
    glBindVertexArray(m_vao_handle);

    glBindVertexBuffer(0, vertex_buffer_handle, vertex_buffer_offset, layout.vertex_size);

    std::size_t offset = 0;
    std::size_t attrib_id = 0;
    for (auto attrib : layout.vertex_attirbutes)
    {
        glEnableVertexAttribArray(attrib_id);

        glVertexAttribFormat(attrib_id,
                             attrib.count,
                             attrib.type_id,
                             attrib.is_normalized,
                             static_cast<GLuint>(offset));

        glVertexAttribBinding(attrib_id, 0);
        attrib_id++;
        offset += attrib.size;
    }
    glVertexBindingDivisor(0, 0);
    glCheckError();

    //! instance buffer is created only when we use instanced rendering
    if (layout.instanced_attributes.empty())
    {
        glBindVertexArray(0);
        return;
    }

    glBindVertexBuffer(1, instance_buffer_handle, instance_buffer_offset, layout.instance_size);
    offset = 0;

    for (auto attrib : layout.instanced_attributes)
    {
        glEnableVertexAttribArray(attrib_id);

        if (attrib.type_id == GL_INT || attrib.type_id == GL_UNSIGNED_INT)
        {
            glVertexAttribIFormat(attrib_id,
                                  attrib.count,
                                  attrib.type_id,
                                  static_cast<GLuint>(offset));
        }
        else
        {
            glVertexAttribFormat(attrib_id,
                                 attrib.count,
                                 attrib.type_id,
                                 attrib.is_normalized,
                                 static_cast<GLuint>(offset));
        }

        glVertexAttribBinding(attrib_id, 1);

        offset += attrib.size;
        attrib_id++;
    }
    glVertexBindingDivisor(1, 1);

    glCheckError();

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void VertexArrayObject::bind() const
{
    glBindVertexArray(m_vao_handle);
}
    
GLuint VertexArrayObject::getHandle()const
{
    return m_vao_handle;
}