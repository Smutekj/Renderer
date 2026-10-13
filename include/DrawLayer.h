#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <map>

#include <FrameBuffer.h>
#include <Renderer.h>
#include <Rectangle.h>

class PostEffect;

class DrawLayer
{
public:
    DrawLayer(int width, int height);
    DrawLayer(int width, int height, TextureOptions options, int mult = 1);

    void toggleActivate();

    void resize(int w, int h);
    
    bool isActive() const;

    void draw(Renderer &window_rend, const glm::mat4& view_mat);

    void drawDirectly(Renderer &canvas);
    
    std::size_t addEffect(std::unique_ptr<PostEffect> effect);
    void removeEffect(std::size_t id);
    PostEffect* getEffect(std::size_t id);
    std::size_t effectsCount()const;

    void setBackground(Color c);
    Color getBackground();

public:
    FrameBuffer m_pixels; //!< pixels of the main canvas
    Renderer m_canvas;    //!< main canvas to draw into

private:
    int m_mult = 1;

    FrameBuffer m_tmp_pixels1; //!< helper pixels to do post effects
    Renderer m_tmp_canvas1;    //!< helper canvas to do post effects

    FrameBuffer m_tmp_pixels2; //!< helper pixels to do post effects
    Renderer m_tmp_canvas2;    //!< helper canvas to do post effects
    
    ScreenSprite m_screen_sprite;

    std::vector<std::unique_ptr<PostEffect>> m_effects;

    Color m_background_color = {0, 0, 0, 0};

    bool m_is_active = true;
};

struct LayersHolder
{
    

    DrawLayer &addLayer(std::string name, int depth, TextureOptions options = {}, int height = 800, int width = 600, int mult = 1);
    // DrawLayer &addLayerOnTop(std::string name);
    // DrawLayer &addLayerDown(std::string name);
    bool hasLayer(const std::string &name);

    void resize(int w, int h);

    std::shared_ptr<DrawLayer> getLayer(const std::string &name);

    Shader *getShaderP(const std::string &layer, const std::string &shader_id);

    void changeDepth(std::string name, int new_depth);

    void clearAllLayers();

    void setView(View new_view);
    void setView(const std::string &layer_id, View new_view);

    Renderer &getCanvas(const std::string &name);
    Renderer *getCanvasP(const std::string &name);
    FrameBuffer &getPixels(std::string name);
    void activate(const std::string &name);
    bool isActive(const std::string &name);

    void drawInto(Renderer &target, const glm::mat4& view_mat);
    void drawInto(Renderer &target);

public:
    std::unordered_map<std::string, int> m_name2depth;
    std::map<int, std::shared_ptr<DrawLayer>> m_layers;
};

