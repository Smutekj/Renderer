#pragma once


#include "Drawable.h"
#include "Transform.h"
#include "Font.h"
#include "Rect.h"

//! \class Text
//! \brief contains necessary data to draw texts
//!  contains string to draw, color and pointer to font
//! when drawn, the characters are stored as distance fields, therefore
//!  effects like borders should be done using suitable shader.
class Text : public Transform
{

public:
    Text() = default;
    explicit Text(std::string text);
    explicit Text(Font* p_font);
    Text(Font* p_font, const std::string& text);

    void setFont(Font *font);
    Font *getFont() const;

    void setText(const std::string &new_text);
    std::string getText() const;
    const std::wstring &getTextW() const;
    
    void setColor(ColorByte new_color);
    void setAlpha(float alpha);
    const ColorByte &getColor() const;

    Rect<float> getBoundingBox() const;
    float getDepthUnderLine() const;
    float getTextWidth() const;

    float getCursorPosition(std::size_t cursor_pos);
    std::size_t getCursor(float pos);

    void centerAround(const utils::Vector2f &center);
    void centerAroundX(float center_x);
    void centerAroundY(float center_y);

public:
    bool m_draw_bounding_box = false;
    bool m_is_centered = false;
    float m_depth = -std::numeric_limits<float>::infinity();

    ColorByte m_edge_color = {0, 0, 0, 0};
    ColorByte m_glow_color = {0, 0, 0, 0};
    ColorByte m_color = {255, 255, 255, 255};

private:
    Font *m_font = nullptr;
    std::wstring m_text = L"";
};

class MultiLineText
{
public:
    MultiLineText();

    void drawInto(Renderer &canvas);
    void drawInto2(Renderer &canvas);

    void setText(const std::string& text);
    std::string& getText();
    void appendText(const std::string &new_text);

    utils::Vector2f getPosition() const;
    void setPosition(utils::Vector2f position);

    void setPageWidth(float width);
    float getPageWidth() const;
    float getPageHeight() const;
    float calculatePageHeight() ;
    void setPadding(utils::Vector2f padding);
    void setWordSpacing(float spacing);
    void setLineSpacing(float spacing);
    void setScale(float scale);
    void setFont(Font *font);
    float leftTextBorder() const;
    float rightTextBorder() const;
    

public:
    std::string m_text;

    Font *p_font = nullptr;

    utils::Vector2f m_page_padding = {0.f, 0.f};
    utils::Vector2f m_page_position = {0.f, 0.f};
    float m_line_size = 30; //! should be calculated from font probably
    float m_page_width = 600;
    float m_page_height = {0.f}; //! is calculated from text
    float m_line_spacing = 2;
    float m_word_spacing = 10;
    float m_text_scale = 1.;
    bool m_split_words = false;
    float m_depth = std::numeric_limits<float>::infinity();
};

struct TextDrawable : public Drawable<TextDrawable>
{
    using VertexType = SpriteVertexLayout;
    using InstanceType = TextDrawable;

    static BatchRegistry::BatchMaker makeBatchImpl()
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

        layout.max_instance_count = 30000;

        layout.max_vertex_buffer_count = 6; //! vertices are just a square
        layout.instance_size = sizeof(SpriteInstance);
        layout.vertex_attirbutes = SpriteVertexLayout::getVertexAttributes();
        layout.vertex_size = SpriteVertexLayout::size;

        auto vertex_data = SpriteVertexLayout::getVertexData();
        return [=]()
        { return std::make_unique<DepthBatch<TextInstance>>(vertex_data, layout); };
    }
    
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