// =================================================================================
// Filename:  debug_box_3d_VS.hlsl
// Desc:      vertex shader for rendering 3d boxes: AABB, OBB, etc.
// =================================================================================
#include "const_buffers/cb_camera.hlsli"


//---------------------------
// TYPEDEFS
//---------------------------
struct VS_IN
{
    // per vertex
    float3 posL : POSITION; // vertex position in local

    // per instance
    float3 posBeg : POSITION_BEG; // for AABB,OBB it's a MIN point
    float3 posEnd : POSITION_END; // for AABB,OBB it's a MAX point
    float3 rotation : ROTATION;
    uint color : COLOR;
};

struct VS_OUT
{
    float4 posH : SV_POSITION; // homogeneous position
    uint color : COLOR;
};

//---------------------------
// Vertex Shader
//---------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;

    float3 size = vin.posEnd - vin.posBeg;

    float3 posW = (vin.posL * size) + vin.posBeg;
    
    vout.posH = mul(float4(posW, 1.0f), gViewProj);
    vout.color = vin.color;

    return vout;
}
