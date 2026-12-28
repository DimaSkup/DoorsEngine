//==================================================================================
// Filename:    outline_VS.hlsl
// Desc:        a vertex shader for drawing outline around a model
// 
// Created:     09.10.2026 by DimaSkup
//==================================================================================
#include "const_buffers/cb_per_object.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_rare_changed.hlsli"


//---------------------------
// TYPEDEFS
//---------------------------
struct VS_IN
{
    // data per vertex
    float3 posL : POSITION;     // vertex position in local space
    float2 tex : TEXCOORD;
    float3 normalL : NORMAL;    // vertex normal in local space
};

struct VS_OUT
{
    float4 posH : SV_POSITION;  // homogeneous position
	float2 tex : TEXCOORD;
};


//---------------------------
// VERTEX SHADER
//---------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;
    
    float3 posW = mul(float4(vin.posL, 1.0), gWorld).xyz;
    float3 normalW = normalize(mul(vin.normalL, (float3x3)gWorld));
    
    float4 posClip = mul(float4(posW, 1.0), gViewProj);

    // fix that bitch to have the same outline width
    float3 normalEndW = posW + normalW;
    float4 normalClip = normalize(mul(float4(normalEndW, 1.0), gViewProj));
    
    float2 posNDC = posClip.xy / posClip.w;
    float2 normalNDC = normalClip.xy / normalClip.w;
    
    float2 dir = normalize(normalNDC - posNDC);
    
    float2 viewportSize = float2(gWindowWidth, gWindowHeight);
    
    // pixels => NDC
    float outlineWidth = 6.0;
    float2 offsetNDC = dir * (outlineWidth / viewportSize);
    
    posClip.xy += offsetNDC * posClip.w;
    posClip.z += 0.001;
	
    vout.posH = posClip;
	vout.tex = vin.tex;

    return vout;
}
