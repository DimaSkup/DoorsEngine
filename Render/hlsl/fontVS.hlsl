#include "const_buffers/cb_rare_changed.hlsli"

//---------------------------
// TYPEDEFS
//---------------------------
struct VS_INPUT
{
    float2 pos : POSITION;
    float2 tex : TEXCOORD0;
    uint color : COLOR;
};

struct VS_OUT
{
    float4 posH  : SV_POSITION;
    float2 tex   : TEXCOORD0;
    uint   color : COLOR;
};

//---------------------------
// Vertex Shader
//---------------------------
VS_OUT VS(VS_INPUT vin)
{
    VS_OUT vout;

    // calculate the vertex position against the world, view, and projection matrices
    vout.posH = mul(float4(vin.pos, 0.0, 1.0), gWorldViewOrtho);
   
    vout.tex   = vin.tex;
    vout.color = vin.color;

    return vout;
}
