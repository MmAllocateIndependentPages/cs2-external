// math types
#pragma once
#include <cstdint>
#include <cmath>

struct Vec3 {
    float x, y, z;
    Vec3 operator-(const Vec3& o) const { return { x - o.x, y - o.y, z - o.z }; }
    Vec3 operator+(const Vec3& o) const { return { x + o.x, y + o.y, z + o.z }; }
    Vec3 operator*(float s) const { return { x * s, y * s, z * s }; }
    float length() const { return sqrtf(x * x + y * y + z * z); }
    float length_2d() const { return sqrtf(x * x + y * y); }
};

struct Vec2 { float x, y; };
struct Mat4 { float m[4][4]; };
