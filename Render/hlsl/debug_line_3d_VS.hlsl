// =================================================================================
// Filename:  debug_line_3d_VS.hlsl
// Desc:      vertex shader for rendering 3d debug lines
// =================================================================================
#include "const_buffers/cb_camera.hlsli"


//---------------------------
// TYPEDEFS
//---------------------------
struct VS_IN
{
    // per vertex (not used here)
    float3 posL     : POSITION;
    
    // per instance
    float3 posBeg   : POSITION_BEG;     // for AABB,OBB it's a MIN point
    float3 posEnd   : POSITION_END;     // for AABB,OBB it's a MAX point
    float3 rotation : ROTATION;
    uint   color    : COLOR;
};

struct VS_OUT
{
    float4   posH   : SV_POSITION;    // homogeneous position
    uint     color  : COLOR;
};

//---------------------------
// Vertex Shader
//---------------------------
VS_OUT VS(VS_IN vin, uint vertexID : SV_VertexID)
{
    VS_OUT vout;

    float3 posW = { 0, 0, 0 };
    
    if (vertexID % 2 == 0)
        posW = vin.posBeg;
    else
        posW = vin.posEnd;
    
    vout.posH  = mul(float4(posW, 1.0), gViewProj);
    vout.color = vin.color;

    return vout;
}
