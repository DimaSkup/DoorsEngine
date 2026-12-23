//==================================================================================
// Filename:  tree_lod_GS.hlsl
// Desc:      geometry shader for generation a billboard 
//            which will serve us as a lod of some plant
//==================================================================================
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_per_frame.hlsli"

// how many different billboard images we have for this lod
#define NUM_BILLBOARD_VIEWS 16

//---------------------------
// TYPEDEFS
//---------------------------
struct GS_IN
{
    float4 matAmbient : TEXCOORD0;
    float4 matDiffuse : TEXCOORD1;
    float3 posW       : POSITION;   // xyz = posW
    float4 fog        : COLOR;      // xyz = fog_color, w = fog_lerp
    float3 size_stage : TEXCOORD2;  // xy = size of billboard (in world)
                                    // z = stage (index of billboard on texture atlas)
};

struct GS_OUT
{
    float4 posH         : SV_POSITION;
    float2 tex          : TEXCOORD0;
    float3 normal       : NORMAL;
    float4 matAmbient   : TEXCOORD1;
    float4 matDiffuse   : TEXCOORD2;
    float4 fog	        : TEXCOORD3;   // xyz = fog_color, w = fog_lerp_factor
    float4 projTex      : TEXCOORD4;   // coordinate onto shadow map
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

    static const float du = 1.0 / NUM_BILLBOARD_VIEWS;
    
    // index billboard image 
    const float stage = gin[0].size_stage.z;
    
    const float tu0 = stage * du;
    const float tu1 = tu0 + du;
    
    const float2 tex[4] =
    {
        float2(tu0, 1),   
        float2(tu0, 0),   
        float2(tu1, 1),   
        float2(tu1, 0),   
    };

    // compute the local coordinate system of the billboard relative to the world space
    // such that the billboard is aligned to the Y-axis and faces the eye
    const float3 posW   = gin[0].posW;
    const float2 size   = gin[0].size_stage.xy;
    
    const float3 up     = float3(0, 1, 0);
    const float3 look   = normalize(gCamPosW - posW);
    const float3 right  = cross(up, look);
    
    // compute billboard's triangles in world space (size is encoded
    const float3 halfW  = (0.5 * size.x) * right;
    const float3 height = float3(0, size.y, 0);

    float4 v[4];
    v[0] = float4(posW + halfW,          1.0);  // BR
    v[1] = float4(posW + halfW + height, 1.0);  // TR
    v[2] = float4(posW - halfW,          1.0);  // BL
    v[3] = float4(posW - halfW + height, 1.0);  // TL
    

    // transform quad vertices to clip space and output them as a triangle strip
    GS_OUT gout;
    
    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        gout.posH   	= mul(v[i], gViewProj);
        gout.tex        = tex[i];
        gout.normal     = look;
        gout.matAmbient = gin[0].matAmbient;
        gout.matDiffuse = gin[0].matDiffuse;
        gout.fog        = gin[0].fog;
        gout.projTex    = mul(v[i], gShadowTransform);

        triStream.Append(gout);
    }
}
