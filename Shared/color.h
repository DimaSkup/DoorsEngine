#pragma once

#include <stdint.h>

//---------------------------------------------------------
// helper for packing RGBA color into uint32_t (ABGR)
// (so it can be passed into GPU as packed color)
//---------------------------------------------------------
inline uint32_t PackRGBA(
    const float r,
    const float g,
    const float b,
    const float a)
{
    uint32_t R = (uint32_t)(r * 255.0f);
    uint32_t G = (uint32_t)(g * 255.0f);
    uint32_t B = (uint32_t)(b * 255.0f);
    uint32_t A = (uint32_t)(a * 255.0f);

    return ((R) | (G << 8) | (B << 16) | (A << 24));
}

//---------------------------------------------------------
// helper for unpacking color from uint32_t (ABGR) to float4 (RGBA)
//---------------------------------------------------------
inline void UnpackRGBA(
    const uint32_t c,
    float& r,
    float& g,
    float& b,
    float& a)
{
    // 1.0 / 255.0 == 0.003921f
    r = ((c)       & 0xFF) * 0.003921f;
    g = ((c >> 8)  & 0xFF) * 0.003921f;
    b = ((c >> 16) & 0xFF) * 0.003921f;
    a = ((c >> 24) & 0xFF) * 0.003921f;
}

//---------------------------------------------------------
// Color
//---------------------------------------------------------
class Color
{
public:
    union
    {
        uint32_t rgba;
        struct { uint8_t r, g, b, a; };
    };

public:
	Color();
	Color(uint32_t val);
	Color(uint8_t r, uint8_t g, uint8_t b);
	Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
	Color(const Color & src);

    uint32_t GetAsABGR() const { return PackRGBA(r, g, b, a); }

	Color & operator=(const Color & src);
	bool operator==(const Color & rhs) const;
	bool operator!=(const Color & rhs) const;
};

////////////////////////////////////////////////////////////////////////////////////

namespace Colors
{
	const Color UnloadedTextureColor(255, 255, 255);
	const Color UnhandledTextureColor(250, 0, 0);
}

////////////////////////////////////////////////////////////////////////////////////

inline Color::Color()
    : rgba(0)
{
}

inline Color::Color(uint32_t val)
    : rgba(val)
{
}

inline Color::Color(uint8_t r, uint8_t g, uint8_t b)
    : Color(r, g, b, 255)
{
}

inline Color::Color(uint8_t _r, uint8_t _g, uint8_t _b, uint8_t _a)
    : r(_r), g(_g), b(_b), a(_a)
{
}

inline Color::Color(const Color& src)
    : rgba(src.rgba)
{
}


////////////////////////////////////////////////////////////////////////////////////
//                               PUBLIC OPERATORS
////////////////////////////////////////////////////////////////////////////////////

inline Color& Color::operator=(const Color& src)
{
    if (*this == src)
        return *this;

    this->rgba = src.rgba;
    return *this;
}

inline bool Color::operator==(const Color& rhs) const
{
    return (this->rgba == rhs.rgba);
}

inline bool Color::operator!=(const Color& rhs) const
{
    return !(this->rgba == rhs.rgba);
}
