#pragma once

#include <cmath>
#include <cstdint>
#include <cassert>
#include <type_traits>
#include <numbers>
#include <algorithm>

namespace utils
{

    constexpr bool approx_equal(float a, float b, float epsilon = std::numeric_limits<float>::epsilon())
    {
        return std::abs(a - b) <= 1000. * std::max(std::abs(a), std::abs(b)) * epsilon;
    }
    constexpr bool approx_equal_zero(float a, float epsilon = std::numeric_limits<float>::epsilon())
    {
        return std::abs(a) <= 1000. * epsilon;
    }
    constexpr bool strictly_less(float a, float b, float epsilon = std::numeric_limits<float>::epsilon())
    {
        return (b - a) > std::max(std::abs(a), std::abs(b)) * 10000. * epsilon;
    }

    template <typename T>
    concept Vec2Concept = requires(T v) { v.x; v.y; } && !std::is_scalar_v<T>;
    template <typename T>
    concept ScalarConcept = std::is_scalar_v<T>;

    template <class T>
    struct Vector2
    {
        T x;
        T y;

        constexpr Vector2() = default;
        template <class T1, class T2>
        constexpr Vector2(T1 x, T2 y)
            : x(x), y(y) {}

        template <class VecType>
        constexpr Vector2<T> operator=(VecType &other_vec)
        {
            x = other_vec.x;
            y = other_vec.y;
            return {other_vec.x, other_vec.y};
        }

        template <ScalarConcept S>
        constexpr Vector2(const S value) : x(value), y(value) {}

        template <class T1>
        constexpr Vector2(const Vector2<T1> &coords) : x(coords.x), y(coords.y) {}

        template <Vec2Concept VecType>
        constexpr Vector2(const VecType &coords) : x(coords.x), y(coords.y) {}

        constexpr Vector2 operator+(const Vector2 &v) const
        {
            return {x + v.x, y + v.y};
        }

        constexpr Vector2 operator/(float i) const
        {
            return {x / i, y / i};
        }
        constexpr Vector2 operator*(float i) const
        {
            return {x * i, y * i};
        }

        template <class T1>
        constexpr void operator+=(const utils::Vector2<T1> &v)
        {
            x += v.x;
            y += v.y;
        }

        template <class T1>
        constexpr void operator-=(const utils::Vector2<T1> &v)
        {
            x -= v.x;
            y -= v.y;
        }

        template <class T1>
        constexpr void operator/=(T1 i)
        {
            x /= i;
            y /= i;
        }

        template <class T1>
        constexpr void operator*=(T1 i)
        {
            x *= i;
            y *= i;
        }

        template <class Scalar>
        constexpr Vector2 operator*(Scalar i) const
        {
            return {x * i, y * i};
        }

        constexpr Vector2<T> operator-(const Vector2<T> &v) const
        {
            return {x - v.x, y - v.y};
        }

        constexpr bool operator==(const Vector2<T> &v) const
        {
            if constexpr (std::is_floating_point_v<T>)
            {
                return approx_equal(v.x, x) && approx_equal(v.y, y);
            }
            else
            {
                return v.x == x && v.y == y;
            }
        }
    };

    template <class T, class Scalar>
    constexpr Vector2<T> operator*(Scalar i, const Vector2<T> &v)
    {
        return {v.x * i, v.y * i};
    }

    template <class T>
    constexpr Vector2<T> operator-(const Vector2<T> &v)
    {
        return {-v.x, -v.y};
    }

    using Vector2d = Vector2<double>;
    using Vector2f = Vector2<float>;
    using Vector2i = Vector2<int>;
    using Vector2u = Vector2<uint32_t>;

    template <typename T>
    constexpr float dot(const T &a, const T &b) { return a.x * b.x + a.y * b.y; }
    template <typename T>
    constexpr float dot(const T &&a, const T &&b) { return a.x * b.x + a.y * b.y; }

    template <typename T>
    constexpr float norm2(const T &a) { return dot(a, a); }
    template <typename T>
    constexpr float norm(const T &a) { return std::sqrt(norm2(a)); }
    template <typename T>
    constexpr float dist(const T &a, const T &b) { return std::sqrt(dot(a - b, a - b)); }

    template <class T>
    constexpr float cross(const utils::Vector2<T> &a, const utils::Vector2<T> &b)
    {
        if constexpr (std::is_unsigned_v<T>)
        {
            return static_cast<float>(a.x * b.y) - static_cast<float>(a.y * b.x);
        }
        return a.x * b.y - a.y * b.x;
    }

    template <class T>
    constexpr float orient(const utils::Vector2<T> &a, const utils::Vector2<T> &b, const utils::Vector2<T> &c)
    {
        return cross(b - a, c - a);
    }

    template <class VecType>
    constexpr float orient2(const VecType &a, const VecType &b, const VecType &c)
    {
        return -cross(b - a, c - a);
    }

    constexpr float TOLERANCE = 0.0001f;
    constexpr bool vequal(const utils::Vector2f &a, const utils::Vector2f &b) { return dist(a, b) < TOLERANCE; }

    constexpr bool segmentsIntersect(utils::Vector2f a, utils::Vector2f b, utils::Vector2f c, utils::Vector2f d, utils::Vector2f &hit_point)
    {
        float oa = orient(c, d, a),
              ob = orient(c, d, b),
              oc = orient(a, b, c),
              od = orient(a, b, d);
        // Proper intersection exists iff opposite signs
        bool ab_cond = strictly_less(oa * ob, 0); // || approx_equal_zero(oa) || approx_equal_zero(ob);
        bool cd_cond = strictly_less(oc * od, 0); // || approx_equal_zero(oc) || approx_equal_zero(od);
        if (ab_cond && cd_cond)
        {
            hit_point = (a * ob - b * oa) / (ob - oa);
            assert(!std::isnan(hit_point.x) && !std::isnan(hit_point.y));
            return true;
        }
        return false;
    }

    template <class VecType>
    constexpr bool segmentsIntersect(const VecType &a, const VecType &b, const VecType &c, const VecType &d)
    {

        float oa = orient(c, d, a),
              ob = orient(c, d, b),
              oc = orient(a, b, c),
              od = orient(a, b, d);
        // Proper intersection exists iff opposite signs
        bool ab_cond = strictly_less(oa * ob, 0); // || approx_equal_zero(oa) || approx_equal_zero(ob);
        bool cd_cond = strictly_less(oc * od, 0); // || approx_equal_zero(oc) || approx_equal_zero(od);
        return ab_cond && cd_cond;
    }

    //! NOTE: THIS IS WRONG PROBABLY DO NOT USE AND FIX IT!!!
    template <class VecType>
    constexpr bool segmentsIntersectOrTouch(const VecType &a, const VecType &b, const VecType &c, const VecType &d)
    {
        float oa = orient(c, d, a),
              ob = orient(c, d, b),
              oc = orient(a, b, c),
              od = orient(a, b, d);
        // Proper intersection exists iff opposite signs
        bool ab_cond = strictly_less(oa * ob, 0) || approx_equal_zero(oa) || approx_equal_zero(ob);
        bool cd_cond = strictly_less(oc * od, 0) || approx_equal_zero(oc) || approx_equal_zero(od);
        return ab_cond && cd_cond;
    }

    template <class VecType>
    constexpr bool segmentsIntersectOrTouch(const VecType &a, const VecType &b, const VecType &c, const VecType &d, utils::Vector2f &hit_point)
    {
        float oa = orient(c, d, a),
              ob = orient(c, d, b),
              oc = orient(a, b, c),
              od = orient(a, b, d);
        // Proper intersection exists iff opposite signs
        bool ab_cond = strictly_less(oa * ob, 0) || approx_equal_zero(oa) || approx_equal_zero(ob);
        bool cd_cond = strictly_less(oc * od, 0) || approx_equal_zero(oc) || approx_equal_zero(od);
        if (ab_cond && cd_cond)
        {
            hit_point = (a * ob - b * oa) / (ob - oa);
            assert(!std::isnan(hit_point.x) && !std::isnan(hit_point.y));
            return true;
        }
        return false;
    }

    //! ANGLES AND DIRECTIONS
    constexpr float to_radians = std::numbers::pi_v<float> / 180.f;
    constexpr float to_degrees = 180.f / std::numbers::pi_v<float>;

    constexpr utils::Vector2f angle2dir(float angle)
    {
        return {std::cos(angle), std::sin(angle)};
    }
    constexpr float dir2angle(const utils::Vector2f &dir)
    {
        return std::atan2(dir.y, dir.x);
    }

    constexpr float radians(float degrees)
    {
        return degrees * to_radians;
    }
    constexpr float degrees(float radians)
    {
        return radians * to_degrees;
    }

    constexpr float angleBetween(const utils::Vector2f &v1, const utils::Vector2f &v2)
    {
        return std::atan2(cross(v1, v2), dot(v1, v2));
    }

    constexpr void truncate(utils::Vector2f &vec, float max_value)
    {
        auto speed2 = utils::norm2(vec);
        if (speed2 > max_value * max_value)
        {
            vec *= max_value / std::sqrt(speed2);
        }
    }

    constexpr utils::Vector2f rotate(const utils::Vector2f &input, float angle_rad)
    {
        float c_a = std::cos(angle_rad);
        float s_a = std::sin(angle_rad);
        return {c_a * input.x - s_a * input.y,
                s_a * input.x + c_a * input.y};
    }
    constexpr utils::Vector2f rotate(const utils::Vector2f &input, const utils::Vector2f &orient)
    {
        float c_a = orient.x;
        float s_a = orient.y;
        return {c_a * input.x - s_a * input.y,
                s_a * input.x + c_a * input.y};
    }

} // namespace utils

using Vec2 = utils::Vector2f;
using Vec2i = utils::Vector2i;
