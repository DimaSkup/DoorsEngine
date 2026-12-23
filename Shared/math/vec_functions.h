#pragma once
#include "vec2.h"
#include "vec3.h"
#include "vec4.h"
#include "math_helpers.h"
#include <assert.h>


//==================================================================================
// Vec2
//==================================================================================

inline bool Vec2Eq(const Vec2& va, const Vec2& vb)
{
    return (fabsf(va.x - vb.x) <= EPSILON_E5) &&
           (fabsf(va.y - vb.y) <= EPSILON_E5);
}

//---------------------------------------------------------

inline Vec2 Vec2Add(const Vec2& va, const Vec2& vb)
{
    return Vec2{ va.x+vb.x, va.y+vb.y };
}

//---------------------------------------------------------

inline Vec2 Vec2Sub(const Vec2& va, const Vec2& vb)
{
    return Vec2{va.x-vb.x, va.y-vb.y};
}

//---------------------------------------------------------

inline float Vec2Length(const Vec2& v)
{
    return sqrtf(SQR(v.x) + SQR(v.y));
}

//---------------------------------------------------------

inline void Vec2Lerp(const Vec2& v1, const Vec2& v2, const float factor, Vec2& out)
{
    out.x = lerp(v1.x, v2.x, factor);
    out.y = lerp(v1.y, v2.y, factor);
}

//---------------------------------------------------------

inline float Vec2Dot(const Vec2& v1, const Vec2& v2)
{
    return (v1.x*v2.x) + (v1.y*v2.y);
}

//---------------------------------------------------------

inline void Vec2Normalize(Vec2& v)
{
    const float len = sqrtf(SQR(v.x) + SQR(v.y));

    if (len <= EPSILON_E5)
        return;

    const float invLen = 1.0f / len;
    v.x *= invLen;
    v.y *= invLen;
}


#if 0
//-----------------------------------------------------
// operators
//-----------------------------------------------------

// assignment
inline Vec2& operator = (const Vec2& v)
{
    x = v.x;
    y = v.y;
    return *this;
}

inline Vec2& operator = (const Vec2&& v) noexcept
{
    x = v.x;
    y = v.y;
    return *this;
}

inline Vec2& operator += (const Vec2& v)
{
    x += v.x;
    y += v.y;

    return *this;
}

inline Vec2& operator -= (const Vec2& v)
{
    x -= v.x;
    y -= v.y;
    return *this;
}

inline Vec2& operator *= (const float s)
{
    x *= s;
    y *= s;
    return *this;
}

inline Vec2& operator /= (const float s)
{
    // prevent division by zero
    const float inv = (s == 0.0f) ? 1.0f : 1.0f / s;

    x *= inv;
    y *= inv;
}

// comparison
inline bool operator == (const Vec2& v) const
{
    return FloatEqual(x, v.x) && FloatEqual(y, v.y);
}

inline bool operator != (const Vec2& v) const
{
    return !(*this == v);
}

// negation
inline Vec2 operator - () const
{
    return Vec2(-x, -y);
}
#endif


//==================================================================================
// Vec3: common
//==================================================================================

// check if two input vectors are equal
inline bool Vec3Eq(const Vec3& v1, const Vec3& v2)
{
    return (fabsf(v1.x-v2.x) <= EPSILON_E5) &&
           (fabsf(v1.y-v2.y) <= EPSILON_E5) &&
           (fabsf(v1.z-v2.z) <= EPSILON_E5);
}

// check if two input vectors are equal
inline bool Vec3Eq(const Vec3& v1, const Vec3&& v2)
{
    return (fabsf(v1.x - v2.x) <= EPSILON_E5) &&
           (fabsf(v1.y - v2.y) <= EPSILON_E5) &&
           (fabsf(v1.z - v2.z) <= EPSILON_E5);
}



//==================================================================================
// Vec3
//==================================================================================


#if 0
inline Vec3& operator += (const Vec3& v)
{
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
}

inline Vec3& operator -= (const Vec3& v)
{
    x -= v.x;
    y -= v.y;
    z -= v.z;
    return *this;
}

inline Vec3& operator *= (const float s)
{
    x *= s;
    y *= s;
    z *= s;
    return *this;
}

inline Vec3& operator /= (const float s)
{
    // prevent division by zero
    const float inv = (FloatEqual(s, 0.0f)) ? 1.0f : 1.0f / s;

    x *= inv;
    y *= inv;
    z *= inv;
}

// comparison
inline bool operator == (const Vec3& v) const
{
    return FloatEqual(x, v.x) &&
        FloatEqual(y, v.y) &&
        FloatEqual(z, v.z);
}

// negation
inline Vec3 operator - () const
{
    return Vec3(-x, -y, -z);
}
#endif


inline Vec3 Vec3Add(const Vec3& v1, const Vec3& v2)
{
    return Vec3(v1.x+v2.x, v1.y+v2.y, v1.z+v2.z);
}

//---------------------------------------------------------

inline void Vec3Offset(Vec3& v, const Vec3& offset)
{
    v.x += offset.x;
    v.y += offset.y;
    v.z += offset.z;
}

//---------------------------------------------------------

inline void Vec3Add(const Vec3& v1, const Vec3& v2, Vec3& out)
{
    out.x = v1.x + v2.x;
    out.y = v1.y + v2.y;
    out.z = v1.z + v2.z;
}

//---------------------------------------------------------

inline Vec3 Vec3Sub(const Vec3& v1, const Vec3& v2)
{
    return Vec3(v1.x-v2.x, v1.y-v2.y, v1.z-v2.z);
}

//---------------------------------------------------------

inline void Vec3Sub(const Vec3& v1, const Vec3& v2, Vec3& out)
{
    out.x = v1.x - v2.x;
    out.y = v1.y - v2.y;
    out.z = v1.z - v2.z;
}

//---------------------------------------------------------

inline Vec3 Vec3Mul(const Vec3& v1, const Vec3& v2)
{
    return Vec3(v1.x*v2.x, v1.x*v2.x, v1.x*v2.x);
}

//---------------------------------------------------------

inline void Vec3Scale(Vec3& v, const float s)
{
    v.x *= s;
    v.y *= s;
    v.z *= s;
}

//---------------------------------------------------------

inline Vec3 Vec3Scale(const Vec3& v, const float s)
{
    return {v.x*s, v.y*s, v.z*s};
}

//---------------------------------------------------------

inline Vec3 Vec3Div(const Vec3& v1, const Vec3& v2)
{
    assert((fabsf(v2.x) > EPSILON_E5) && "divide by zero error");
    assert((fabsf(v2.y) > EPSILON_E5) && "divide by zero error");
    assert((fabsf(v2.z) > EPSILON_E5) && "divide by zero error");

    return Vec3(v1.x / v2.x, v1.y / v2.y, v1.z / v2.z);
}

//---------------------------------------------------------

inline Vec3 Vec3Mul(const Vec3& v1, const float s)
{
    return Vec3(v1.x*s, v1.y*s, v1.z*s);
}

//---------------------------------------------------------

inline void Vec3Lerp(const Vec3& v1, const Vec3& v2, const float factor, Vec3& out)
{
    out.x = lerp(v1.x, v2.x, factor);
    out.y = lerp(v1.y, v2.y, factor);
    out.z = lerp(v1.z, v2.z, factor);
}


//==================================================================================
// dot and cross product
//==================================================================================

inline float Vec3Dot(const Vec3& v1, const Vec3& v2)
{
    return (v1.x * v2.x) + (v1.y * v2.y) + (v1.z * v2.z);
}

//---------------------------------------------------------

inline Vec3 Vec3Cross(const Vec3& v1, const Vec3& v2)
{
    return Vec3((v1.y * v2.z) - (v1.z * v2.y),
                (v1.z * v2.x) - (v1.x * v2.z),
                (v1.x * v2.y) - (v1.y * v2.x));
}

//==================================================================================
// length and distance calculations
//==================================================================================
inline float Vec3Length(const Vec3& v)
{
    return sqrtf(Vec3Dot(v, v));
}

//---------------------------------------------------------

inline void Vec3Normalize(Vec3& v)
{
    const float len = Vec3Length(v);

    if (len < EPSILON_E5)
        return;

    const float invLen = 1.0f / len;
    v.x *= invLen;
    v.y *= invLen;
    v.z *= invLen;
}

//---------------------------------------------------------

inline Vec3 Vec3Normalize(Vec3&& v)
{
    const float len = Vec3Length(v);

    if (len < EPSILON_E5)
        return v;

    const float invLen = 1.0f / len;

    return Vec3(
        v.x *= invLen,
        v.y *= invLen,
        v.z *= invLen);
}

//---------------------------------------------------------

inline void Vec3Normalize(const Vec3& v, Vec3& outNormalizedVec)
{
    const float len = Vec3Length(v);

    if (len < EPSILON_E5)
        return;

    const float invLen = 1.0f / len;
    outNormalizedVec.x *= invLen;
    outNormalizedVec.y *= invLen;
    outNormalizedVec.z *= invLen;
}

//---------------------------------------------------------

inline float Vec3Dist(const Vec3& v1, const Vec3& v2)
{
    return Vec3Length(Vec3Sub(v1, v2));
}

//---------------------------------------------------------

inline float Vec3SqrDist(const Vec3& v1, const Vec3& v2)
{
    return (SQR(v1.x-v2.x) + SQR(v1.y-v2.y) + SQR(v1.z-v2.z));
}


//==================================================================================
// operators
//==================================================================================

inline Vec3 operator + (const Vec3& v1, const Vec3& v2)
{
    return Vec3(v1.x + v2.x, v1.y + v2.y, v1.z + v2.z);
}

//---------------------------------------------------------

inline Vec3 operator - (const Vec3& v1, const Vec3& v2)
{
    return Vec3(v1.x - v2.x, v1.y - v2.y, v1.z - v2.z);
}

//---------------------------------------------------------

inline Vec3 operator * (const Vec3& v1, const float s)
{
    return Vec3(v1.x * s, v1.y * s, v1.z * s);
}

//=============================================================================
//                         VEC4 OPERATIONS
//=============================================================================
inline void Vec4Add(const Vec4& v1, const Vec4& v2, Vec4& out)
{
    out.x = v1.x + v2.x;
    out.y = v1.y + v2.y;
    out.z = v1.z + v2.z;
    out.w = v1.w + v2.w;
}

inline Vec4 Vec4Add(const Vec4& v1, const Vec4& v2)
{
    return Vec4(v1.x+v2.x, v1.y+v2.y, v1.z+v2.z, v1.w+v2.w);
}

inline void Vec4Sub(const Vec4& v1, const Vec4& v2, Vec4& out)
{
    out.x = v1.x - v2.x;
    out.y = v1.y - v2.y;
    out.z = v1.z - v2.z;
    out.w = v1.w - v2.w;
}

inline Vec4 Vec4Sub(const Vec4& v1, const Vec4& v2)
{
    return Vec4(v1.x-v2.x, v1.y-v2.y, v1.z-v2.z, v1.w-v2.w);
}
