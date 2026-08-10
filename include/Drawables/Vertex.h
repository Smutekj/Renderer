#pragma once

#include "Utils/Vector2.h"
#include "Color.h"


//! \struct Vertex
//! \brief Vertex data sent into shaders
struct Vertex
{
    Vec2 pos;
    Color color;
    Vec2 tex_coord;
    float depth = -std::numeric_limits<float>::infinity();
};

