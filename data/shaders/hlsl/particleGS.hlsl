// =================================================================================
// Filename:     particleGS.hlsl
// Description:  a geometry shader (GS) to expand a point sprite into a y-axis
//               aligned billboard that faces the camera
// =================================================================================
#include "const_buffers/cb_camera.hlsli"


//---------------------------
// TYPEDEFS
//---------------------------
struct GS_IN
{
    float4 color        : COLOR;
    float3 posW         : POSITION;       // particle (point) center position in world
    float2 uv0          : TEXCOORD0;
    float2 uv1          : TEXCOORD1;
    float2 sizeW        : TEXCOORD2;           // width and height of the particle
};

struct GS_OUT
{
	float4 posH         : SV_POSITION;
	float4 posW         : TEXCOORD0;   // xyz = posW (particle center pos)
	float4 color        : TEXCOORD1;   // rgb = color, a = translucency
	float4 tex          : TEXCOORD2;   // xy = tex
};

//---------------------------
// GEOMETRY SHADER
//---------------------------
[maxvertexcount(4)]
void GS(
    point GS_IN gin[1],
    uint primID : SV_PrimitiveID,
    inout TriangleStream<GS_OUT> triStream)
{
    // we expand each point into a quad (4 vertices), so the maximum number
    // of vertices we output per geometry shader invocation is 4

    const float2 uv0 = gin[0].uv0;
    const float2 uv1 = gin[0].uv1;

    const float2 texC[4] =
    {
        float2(uv0.x, uv1.y),
        uv0,
        uv1,
        float2(uv1.x, uv0.y)
    };

    // compute the local coordinate system of the sprite relative to the world space
    // such that the billboard is aligned to the y-axis and faces the eye
    float3 up       = float3(0.0f, 1.0f, 0.0f);
    float3 look     = normalize(gCamPosW - gin[0].posW);
    float3 rightVec = normalize(cross(up, look));
    
    up = cross(look, rightVec);

    
    // compute triangle strip vertices (quad) in world space
    const float halfWidth  = 0.5 * gin[0].sizeW.x;
    const float halfHeight = 0.5 * gin[0].sizeW.y;

    
    float4 v[4];
    v[0] = float4(gin[0].posW + halfWidth * rightVec - halfHeight * up, 1.0);
    v[1] = float4(gin[0].posW + halfWidth * rightVec + halfHeight * up, 1.0);
    v[2] = float4(gin[0].posW - halfWidth * rightVec - halfHeight * up, 1.0);
    v[3] = float4(gin[0].posW - halfWidth * rightVec + halfHeight * up, 1.0);

    
    // transform quad vertices to clip space and output them as a triangle strip
    GS_OUT gout;
    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        gout.posH   = mul(v[i], gViewProj);
        gout.posW   = float4(v[i].xyz, 0);
        gout.color  = gin[0].color;   // rgb color + translucency
        gout.tex    = float4(texC[i].xy, 0, 0);

        triStream.Append(gout);
    }
}
