#pragma once

#include <memory>

#include "Rect.h"
#include "RenderTarget.h"
#include "BatchConfig.h"
#include "ShaderHolder.h"
#include "View.h"
#include "Batch.h"
#include "BlendParams.h"
#include "Sprite.h"
#include "Drawable.h"
#include <glm/fwd.hpp>

class Text;
class Texture;
class Font;
class RectangleSimple;

//! \class Renderer
//! \brief acts as a canvas, with draw functions for:
//! \brief sprites, circles, rectangles, text, and vertex arrays
//! internally batches draw calls. Once the user wants to actually perform the batched draw calls (that is call the GL functions)
//! drawAll() method should be used to do the actual GL calls and to do the actual screen drawing
class Renderer
{

public:
    explicit Renderer(RenderTarget &target);
    Renderer();

    void drawSprite(Sprite &sprite, const std::string &shader_id = "SpriteDefault");
    void drawText(const Text &text, const std::string &shader_id = "TextDefault");
    void drawText2(const Text &text, const std::string &shader_id = "TextDefaultSDF");
    void drawRectangle(RectangleSimple &r, const std::string &shader_id = "VertexArrayDefault");
    void drawLineBatched(Vec2 point_a, Vec2 point_b, float thickness, Color color);
    void drawCricleBatched(Vec2 center, float radius, Color color, int n_verts = 32);
    void drawPartialCircle(Vec2 center, float radius, float angle_start, float angle_end, Color color, int n_verts = 32);
    void drawEllipseBatched(Vec2 center, float angle, const utils::Vector2f &scale, Color color, int n_verts = 51, std::string shader_id = "VertexArrayDefault");
    void drawVertices(const std::vector<Vertex> &verts, const std::string &shader_id = "VertexArrayDefault", std::shared_ptr<Texture> p_texture = nullptr);
    void drawVertices(const std::vector<Vertex> &verts, ShaderProgram &shader, TextureArray texture_ids = TextureArray{});
    void drawVertices(const std::vector<Vertex> &verts, Shader &shader, TextureArray texture_ids);

    template <class DrawableT>
    void drawBatched(DrawableT &drawable, const std::string &shader_id, TextureArray textures = {0, 0});

    template <class DrawableT>
    void drawBatched(DrawableT &drawable, TextureArray textures, ShaderProgram *p_shader_program);

    template <class DrawableT>
    void drawBatched(DrawableT &drawable, TextureArray textures);

    template <class DrawableT>
    void drawBatched(DrawableT &drawable);

    template <class DrawableT>
    void registerDrawable();
    template <class DrawableT>
    void registerDrawable(ShaderProgram &default_shader);

    void drawAll();
    void drawAll(const glm::mat4 &view_mat);
    void drawAllInto(RenderTarget &target);
    void drawAllInto(RenderTarget &target, const glm::mat4 &view_mat);
    void resetBatches();

    utils::Vector2i getTargetSize() const;
    RenderTarget &getTarget();

    void clear(Color c);

    ShaderHolder &getShaders();
    bool hasShader(std::string id);
    void addShader(std::string id, std::string vertex_path, std::string fragment_path);
    Shader &getShader(const std::string &id);
    Shader *getShaderP(const std::string &id);
    bool setShadersPath(std::filesystem::path directory);

    utils::Vector2f getMouseInWorld();
    utils::Vector2i getMouseInScreen();

    View getDefaultView() const;

    void setTarget(RenderTarget &target);

private:
    void drawSpriteUnpacked(Vec2 center,
                            Vec2 scale,
                            float angle,
                            ColorByte color,
                            Rect<float> tex_rect,
                            Vec2 texture_size,
                            float depth,
                            TextureArray &textures, const std::string &shader_id);

    bool checkShader(const std::string &shader_id);

public:
    View m_view;                 //!< view defines what part of the world we "look at" and thus draw
    Rect<float> m_viewport;      //!< viewport defines part of the window, we draw into
    BlendParams m_blend_factors; //!< OpenGL factors of the blend equation

private:
    //! dirty flags
    bool m_blend_factors_changed = true;
    bool m_viewport_changed = true;

    ShaderHolder m_shaders; //!< stores shaders that we can use in this canvas

    BatchRegistry m_batches;

    RenderTarget *m_target; //!< the actual draw target
                            //
    GLuint m_view_ubo;
};

//! \brief utility function to pass a texture into a buffer via a shader
void renderToTraget(Renderer &target, const Texture &source, const std::string &shader_id);
void renderToTarget(RenderTarget &target, const Texture &source, Shader &shader);

template <class DrawableT>
void Renderer::drawBatched(DrawableT &drawable, const std::string &shader_id, TextureArray textures)
{
    Shader &shader = m_shaders.get(shader_id);

    BatchConfig config(textures, &shader);
    m_batches.pushInstance(drawable.getInstance(), config);
}

template <class DrawableT>
void Renderer::drawBatched(DrawableT &drawable, TextureArray textures)
{
    BatchConfig config(textures, DrawableT::p_default_shader);
    m_batches.pushDrawable(drawable.getInstance(), config);
}

template <class DrawableT>
void Renderer::drawBatched(DrawableT &drawable)
{
    BatchConfig config(TextureArray{}, DrawableT::p_default_shader);
    m_batches.pushDrawable(drawable.getInstance(), config);
}

template <class DrawableT>
void Renderer::drawBatched(DrawableT &drawable, TextureArray textures, ShaderProgram *p_shader_program)
{
    BatchConfig config(textures,
                       p_shader_program ? p_shader_program : DrawableT::p_default_shader);

    m_batches.pushDrawable(drawable.getInstance(), config);
}

template <>
void Renderer::drawBatched<RectangleSimple>(RectangleSimple &rect, TextureArray textures, ShaderProgram *p_shader_program);

template <class DrawableT>
void Renderer::registerDrawable()
{
    if (DrawableT::ID == NULL_DRAWABLE_ID)
    {
        DrawableT::ID = g_global_drawable_id;
        g_global_drawable_id++;
    }
    m_batches.registerBatch<DrawableT>(DrawableT::makeBatch());
}

template <class DrawableT>
void Renderer::registerDrawable(ShaderProgram &default_shader)
{
    if (DrawableT::ID == NULL_DRAWABLE_ID)
    {
        DrawableT::ID = g_global_drawable_id;
        g_global_drawable_id++;
    }

    m_batches.registerBatch<DrawableT>(DrawableT::makeBatch());

    Drawable<DrawableT>::p_default_shader = &default_shader;
}
