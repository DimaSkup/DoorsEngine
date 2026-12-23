//==================================================================================
// Desc:  a pixel shader for text rendering
//==================================================================================
#include "const_buffers/cb_font.hlsli"

//---------------------------
// GLOBALS
//---------------------------
Texture2D    fontTexture    : register(t20);
SamplerState gSamLinearWrap : register(s3);

//---------------------------
// TYPEDEFS
//---------------------------
struct PixelInputType
{
    float4 position : SV_POSITION;
    float2 tex      : TEXCOORD0;
};

//---------------------------
// Pixel Shader
//---------------------------
float4 PS(PixelInputType input) : SV_TARGET
{
    return gPixelColor * fontTexture.Sample(gSamLinearWrap, input.tex);
}
