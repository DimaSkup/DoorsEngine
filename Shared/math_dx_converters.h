//---------------------------------------------------------
// some types convertation helpers (from custom types to DX and vise versa)
//---------------------------------------------------------
#pragma once
#include "math/vec3.h"
#include "math/vec4.h"
#include <DirectXMath.h>


inline Vec3 ToVec3(const DirectX::XMFLOAT3& v)
{
    return Vec3(v.x, v.y, v.z);
}

inline Vec3 ToVec3(const DirectX::XMVECTOR& v)
{
    return Vec3(v.m128_f32);
}

inline Vec4 ToVec4(const DirectX::XMFLOAT4& v)
{
    return Vec4(v.x, v.y, v.z, v.w);
}

inline Vec4 ToVec4(const DirectX::XMVECTOR& v)
{
    return Vec4(v.m128_f32);
}

inline DirectX::XMFLOAT3 ToFloat3(const Vec3& v)
{
    return DirectX::XMFLOAT3(v.x, v.y, v.z);
}

inline DirectX::XMVECTOR ToXmVec(const Vec3& v, float w)
{
    return DirectX::XMVECTOR{ v.x, v.y, v.z, w };
}

inline DirectX::XMVECTOR ToXmVec(const Vec4& v)
{
    return DirectX::XMVECTOR{ v.x, v.y, v.z, v.w };
}
