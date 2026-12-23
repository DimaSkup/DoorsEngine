// =================================================================================
// Filename:  debug_line_2d_VS.hlsl
// Desc:      a vertex shader for rendering 2d lines
// =================================================================================
#include "const_buffers/cb_rare_changed.hlsli"

//---------------------------
// TYPEDEFS
//---------------------------
struct VS_IN
{
    float3 posBeg   : POSITION_BEG;
    float3 posEnd   : POSITION_END;
    float3 rotation : ROTATION;
    uint   color    : COLOR;
};

struct VS_OUT
{
    float4 posH      : SV_POSITION; // homogeneous clip space
    uint   color     : COLOR;
    float  width     : TEXCOORD0;
    float  dotLength : TEXCOORD1;
    float  gapLength : TEXCOORD2;
};

//---------------------------
// Vertex Shader
//---------------------------
VS_OUT VS(VS_IN vin, uint vertexID : SV_VertexID)
{
    VS_OUT vout;

    float2 pos = { 0, 0 };
    
    if (vertexID % 2 == 0)
        pos = vin.posBeg.xy;
    else
        pos = vin.posEnd.xy;

    // pixel coords => clip space
    pos.x = (+2 * pos.x / gWindowWidth)  - 1.0;
    pos.y = (-2 * pos.y / gWindowHeight) + 1.0;
    
    vout.posH  = float4(pos.xy, 0.0, 1.0);
    vout.color = vin.color;

    // into "ROTATION" we pack params of the line
    vout.width     = vin.rotation.x;
    vout.dotLength = vin.rotation.y;
    vout.gapLength = vin.rotation.z;
    
    return vout;
}
