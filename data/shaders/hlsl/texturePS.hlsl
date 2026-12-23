//==================================================================================
// Filename:  texturePS.hlsl
// Desc:      pixel shader for texturing
//==================================================================================
#include "helpers/light.hlsli"
#include "const_buffers/cb_rare_changed.hlsli"


//---------------------------
// GLOBALS
//---------------------------
Texture2D    gTextures[22]  : register(t100);
SamplerState gBasicSampler  : register(s0);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_IN
{
    float4   posH       : SV_POSITION;    // homogeneous position
    float3   posW       : POSITION;       // position in world
    float2   tex        : TEXCOORD;
};


//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_IN pin) : SV_TARGET
{
    float4 finalColor = gTextures[1].Sample(gBasicSampler, pin.tex);
    
    if (gAlphaClipping)
        clip(finalColor.a - 0.1f);

    return finalColor;
}
