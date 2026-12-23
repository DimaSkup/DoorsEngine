//==================================================================================
// Filename:  tree_lod_GS.hlsl
// Desc:      geometry shader for generation a billboard 
//            which will serve us as a lod of some plant
//==================================================================================
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_per_frame.hlsli"

// how many different billboard images we have for this lod
#define NUM_BILLBOARD_VIEWS 16.0


//---------------------------
// TYPEDEFS
//---------------------------
struct GS_IN
{
    matrix world        : WORLD;
    float3 posW         : POSITION;
    float4 matAmbient   : MAT_AMBIENT;
    float4 matDiffuse   : MAT_DIFFUSE;
    float2 blend_dist   : TEXCOORD0;    // x = blend_factor btw two billboards, y = distance btw camera and vertex
    float4 fog          : TEXCOORD1;    // xyz = fog_color, w = fog_lerp_factor
    float2 stages       : TEXCOORD2;    // xy = stage: indices of left and right billboards
    float2 size         : TEXCOORD3;    // xy = width and height of billboard (in world)
};

struct GS_OUT
{
    float4 posH         : SV_POSITION;
    matrix world        : WORLD;
    
    float3 posW         : POSITION;
    float4 matAmbient   : MAT_AMBIENT;
    float4 matDiffuse   : MAT_DIFFUSE;
    float2 blend_dist   : TEXCOORD0;    // x = blend_factor btw two billboards, y = distance btw camera and vertex
    float4 fog          : TEXCOORD1;    // xyz = fog_color, w = fog_lerp_factor
    float4 tex          : TEXCOORD2;    // xy = tex for 1st billboard, zw = tex for 2nd billboard
    float4 projTex      : TEXCOORD3;    // coordinate onto shadow map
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

    float stageL = gin[0].stages.x;
    float stageR = gin[0].stages.y;

    float2 tex0[4] =
    {
        float2(0, 1),   
        float2(0, 0),   
        float2(1, 1),   
        float2(1, 0),   
    };
    
    float2 tex1[4] =
    {
        float2(0, 1),   
        float2(0, 0),   
        float2(1, 1),   
        float2(1, 0),   
    };
    
    static const float du = 1.0 / NUM_BILLBOARD_VIEWS;
    
    tex0[0].x = stageL * du;
    tex0[1].x = tex0[0].x;
    
    tex0[2].x = stageL * du + du;
    tex0[3].x = tex0[2].x;

    [flatten]
    if (stageR >= NUM_BILLBOARD_VIEWS)
        stageR = 0.0;
    
    tex1[0].x = stageR * du;
    tex1[1].x = tex1[0].x;
    
    tex1[2].x = stageR * du + du;
    tex1[3].x = tex1[2].x;

    
    // compute the local coordinate system of the billboard relative to the world space
    // such that the billboard is aligned to the Y-axis and faces the eye
    const float3 posW = gin[0].posW;

    // calc unit normal vector of billboard and distance to it
    const float3 up        = float3(0, 1, 0);
    const float  distToEye = gin[0].blend_dist.y;
    const float3 look      = (gCamPosW - posW) * rcp(distToEye);
    const float3 right     = cross(up, look);

    // compute billboard's triangles in world space (size is encoded
    const float3 halfW  = (0.5 * gin[0].size.x) * right;
    const float3 height = float3(0, gin[0].size.y, 0);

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
        gout.posH   	        = mul(v[i], gViewProj);
        gout.world              = gin[0].world;

        gout.posW               = v[i].xyz;
        gout.matAmbient         = gin[0].matAmbient;
        gout.matDiffuse         = gin[0].matDiffuse;
        gout.blend_dist         = gin[0].blend_dist;
        gout.fog                = gin[0].fog;
        gout.tex     	        = float4(tex0[i], tex1[i]),
        gout.projTex            = mul(v[i], gShadowTransform),

        triStream.Append(gout);
    }
}
