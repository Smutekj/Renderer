#include "DrawLayer.h"

#include "Logging.h"
#include "Sprite.h"
#include "PostEffects.h"
#include "CommonShaders.inl"
#include "ViewMatrix.h"

DrawLayer::DrawLayer(int width, int height) : m_pixels(width, height),
                                              m_canvas(m_pixels),
                                              m_tmp_pixels1(width, height),
                                              m_tmp_canvas1(m_tmp_pixels1),
                                              m_tmp_pixels2(width, height),
                                              m_tmp_canvas2(m_tmp_pixels2)
{
}

DrawLayer::DrawLayer(int width, int height, TextureOptions options, int mult) : m_mult(mult),
                                                                                m_pixels(width, height, options),
                                                                                m_canvas(m_pixels),
                                                                                m_tmp_pixels1(width, height, options),
                                                                                m_tmp_canvas1(m_tmp_pixels1),
                                                                                m_tmp_pixels2(width, height, options),
                                                                                m_tmp_canvas2(m_tmp_pixels2)
{
}

void DrawLayer::resize(int w, int h)
{

    m_pixels.resize(w / m_mult, h / m_mult);
    m_tmp_pixels1.resize(w / m_mult, h / m_mult);
    m_tmp_pixels2.resize(w / m_mult, h / m_mult);

    for (auto &effect : m_effects)
    {
        effect->resize(w / m_mult, h / m_mult);
    }
}

void DrawLayer::toggleActivate()
{
    m_is_active = !m_is_active;
}

bool DrawLayer::isActive() const
{
    return m_is_active;
}

PostEffect *DrawLayer::getEffect(std::size_t id)
{
    if (id >= m_effects.size())
    {
        return nullptr;
    }
    return m_effects.at(id).get();
}

void DrawLayer::draw(Renderer &window_rend, const glm::mat4 &view_mat)
{
    int n_effects = m_effects.size();
    if (n_effects >= 2)
    {
        assert(false);
        // assert(n_effects % 2 != 1); //! not working with odd number of effects!
        // m_tmp_canvas1.clear({0, 0, 0, 0});
        // m_effects.at(0)->process(m_pixels.getTexture(), m_tmp_canvas1);
        // for (int i = 1; i < n_effects - 1; ++i)
        // {
        //     auto &source = i % 2 == 1 ? m_tmp_pixels1.getTexture() : m_tmp_pixels2.getTexture();
        //     auto &target = i % 2 == 1 ? m_tmp_canvas2 : m_tmp_canvas1;
        //     m_effects.at(i)->process(source, target);
        // }

        // auto &source = n_effects % 2 == 0 ? m_tmp_pixels1.getTexture() : m_tmp_pixels2.getTexture();
        // m_effects.at(n_effects - 1)->process(source, window_rend);
    }
    else if (n_effects == 1)
    {
        m_canvas.drawAll(view_mat);
        m_effects.at(0)->process(m_pixels.getTexture(), window_rend);
    }
    else if (n_effects == 0)
    {
        m_canvas.drawAllInto(window_rend.getTarget(), view_mat);
    }
}

void DrawLayer::drawDirectly(Renderer &target)
{
    static Shader s_full_pass(std::string{vertex_sprite_code_direct}, std::string{fragment_fullpass_texture_code});
    Rectf viewport = target.m_viewport;
    Vec2 target_size = target.getTargetSize();
    glViewport(viewport.pos_x * target_size.x,
               viewport.pos_y * target_size.y,
               viewport.width * target_size.x,
               viewport.height * target_size.y);
    m_screen_sprite.draw(target.getTarget(), s_full_pass, m_pixels.getTexture());
}

std::size_t DrawLayer::addEffect(std::unique_ptr<PostEffect> effect)
{
    m_effects.push_back(std::move(effect));
    return m_effects.size() - 1;
}

void DrawLayer::removeEffect(std::size_t id)
{
    if (id >= m_effects.size())
    {
        LOGW("Cannot remove effect. Invalid id: %lu", id);
        return;
    }

    m_effects.erase(m_effects.begin() + id);
}
std::size_t DrawLayer::effectsCount() const
{
    return m_effects.size();
}

void DrawLayer::setBackground(Color c)
{
    m_background_color = c;
}

Color DrawLayer::getBackground()
{
    return m_background_color;
}

DrawLayer &LayersHolder::addLayer(std::string name, int depth, TextureOptions options, int height, int width, int mult)
{
    auto new_layer = std::make_shared<DrawLayer>(height, width, options, mult);
    m_layers[depth] = new_layer;
    m_name2depth[name] = depth;
    return *new_layer;
}

bool LayersHolder::hasLayer(const std::string &name)
{
    return m_name2depth.count(name) > 0;
}

std::shared_ptr<DrawLayer> LayersHolder::getLayer(const std::string &name)
{
    if (!hasLayer(name))
    {
        return nullptr;
    }
    assert(m_layers.count(m_name2depth.at(name)) > 0);
    return m_layers.at(m_name2depth.at(name));
}

void LayersHolder::activate(const std::string &name)
{
    auto layer = getLayer(name);
    if (layer)
    {
        layer->toggleActivate();
    }
}

bool LayersHolder::isActive(const std::string &name)
{
    auto layer = getLayer(name);
    if (layer)
    {
        return layer->isActive();
    }
    return false;
}

Shader *LayersHolder::getShaderP(const std::string &layer_name, const std::string &shader_id)
{
    auto layer = getLayer(layer_name);
    if (layer)
    {

        auto &canvas = layer->m_canvas;
        if (canvas.hasShader(shader_id))
        {
            return &canvas.getShader(shader_id);
        }
    }
    return nullptr;
}
void LayersHolder::changeDepth(std::string name, int new_depth)
{

    auto layer = getLayer(name);
    if (layer)
    {
        auto old_depth = m_name2depth.at(name);
        if (m_layers.count(new_depth) > 0) //! if depth already exists do nothing
        {
            return;
        }
        //! otherwise remove old_depth and add new depth
        m_layers.erase(old_depth);
        m_name2depth.at(name) = new_depth;
        m_layers[new_depth] = layer;
    }
}

Renderer &LayersHolder::getCanvas(const std::string &name)
{
    return m_layers.at(m_name2depth.at(name))->m_canvas;
}
Renderer *LayersHolder::getCanvasP(const std::string &name)
{
    if (hasLayer(name))
    {
        return &getCanvas(name);
    }
    return nullptr;
}

FrameBuffer &LayersHolder::getPixels(std::string name)
{
    return m_layers.at(m_name2depth.at(name))->m_pixels;
}

void LayersHolder::clearAllLayers()
{
    for (auto &[depth, layer] : m_layers)
    {
        layer->m_pixels.clear(layer->getBackground());
    }
}
void LayersHolder::setView(View new_view)
{
    for (auto &[depth, layer] : m_layers)
    {
        layer->m_canvas.m_view = new_view;
    }
}
void LayersHolder::setView(const std::string &layer_id, View new_view)
{
    if (m_name2depth.count(layer_id) == 0)
    {
        return;
    }
    m_layers.at(m_name2depth.at(layer_id))->m_canvas.m_view = new_view;
}

void LayersHolder::drawInto(Renderer &target)
{
    drawInto(target, getMatrix(target.m_view));    
}
void LayersHolder::drawInto(Renderer &target, const glm::mat4 &view_mat)
{
    glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, sizeof("Draw Layers"), "Draw Layers");
    for (auto &[depth, layer] : m_layers)
    {
        if (layer->isActive())
        {
            layer->draw(target, view_mat);
        }
    }
    glPopDebugGroup();
}

void LayersHolder::resize(int w, int h)
{
    for (auto &[d, canvas] : m_layers)
    {
        canvas->resize(w, h);
    }
}