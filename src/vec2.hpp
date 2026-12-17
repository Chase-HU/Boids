#pragma once 
#include <cmath>

struct Vec2
{
    float x = 0.0f;
    float y = 0.0f;

    Vec2 operator+(const Vec2& o) const {
        return {x + o.x, y + o.y};
    }

    Vec2 operator-(const Vec2& o) const {
        return {x - o.x, y - o.y};
    }

    Vec2 operator*(float s) const {
        return {x*s, y*s};
    }

    Vec2 operator+=(const Vec2& o) {
        x += o.x; y += o.y;
        return *this;
    }

    Vec2 operator-=(const Vec2& o) {
        x -= o.x; y -= o.y;
        return *this;
    }

    Vec2 operator*=(float s) {
        x *= s; y *= s;
        return *this;
    }

    float lengthSq() const {
        return (x*x + y*y);
    }

    float length() const {
        return std::sqrt(lengthSq());
    }

    Vec2 normalized() const {
        float len = length();
        if (len > 0.0f) return {x / len, y / len};
        return {0.0f, 0.0f};
    }

};
