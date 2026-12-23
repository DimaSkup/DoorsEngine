//---------------------------
// a const buffer for font params
//---------------------------
#ifndef CB_FONT_HLSLI
#define CB_FONT_HLSLI

cbuffer PixelBuffer : register(b1)
{
    float4 gPixelColor; // pixel colour value for the font
};

#endif
