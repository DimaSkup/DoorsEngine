//==================================================================================
// Desc:  a pixel shader for text rendering
//==================================================================================
#include "const_buffers/cb_font.hlsli"
#define div_255(x) ((x) * 0.003921f)

//---------------------------
// GLOBALS
//---------------------------
Texture2D    fontTex        : register(t20);
SamplerState gSamLinearWrap : register(s3);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_IN
{
    float4 posH  : SV_POSITION;
    float2 tex   : TEXCOORD0;
    uint   color : COLOR;
};

//---------------------------
// Pixel Shader
//---------------------------
float4 PS(PS_IN pin) : SV_TARGET
{
    float r = div_255(pin.color & 0xFF);
    float g = div_255((pin.color >> 8) & 0xFF);
    float b = div_255((pin.color >> 16) & 0xFF);
    float a = div_255((pin.color >> 24) & 0xFF);
	
    float4 tex = fontTex.Sample(gSamLinearWrap, pin.tex);
    clip(tex.a - 0.1);

    return float4(tex.rgb * float3(r, g, b), tex.a * a);
}
