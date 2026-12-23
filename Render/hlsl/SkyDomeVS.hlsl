// =================================================================================
// Filename:     SkyDomeVS.hlsl
// Description:  vertex shader for sky rendering
// =================================================================================
#include "const_buffers/cb_rare_changed.hlsli"
#include "const_buffers/cb_camera.hlsli"


//---------------------------
// TYPEDEFS
//---------------------------
struct VS_INPUT
{ 
    float3 posL   : POSITION;       // position of the vertex in local space
};

struct VS_OUTPUT
{
    float4 posH   : SV_POSITION;    // homogeneous position
    float3 posL   : POSITION;       // position of the vertex in local space
};

//---------------------------
// Vertex Shader
//---------------------------
VS_OUTPUT VS(VS_INPUT vin)
{
    VS_OUTPUT vout;

    const float3 posW = vin.posL + gSkyboxOffset + gCamPosW;

    // set z = w so that z/w = 1 (i.e., skydome always on far plane)
    vout.posH = mul(float4(posW, 1.0), gViewProj).xyww;

    // use local vertex position as cubemap lookup vector
    vout.posL = vin.posL;

    return vout;
}
