//=============================================================================
// Filename:  spriteGS.hlsl
// Desc:      geometry shader for generation of a sprite quad from a single point
//=============================================================================
#include "const_buffers/cb_rare_changed.hlsli"

//---------------------------
// TYPEDEFS
//---------------------------
struct GS_IN
{
    float2 pos          : POSITION;               // sprite's top left pos
    float2 size         : SIZE;                   // sprite's width and height
    float  translucency : TRANSLUCENCY;           // sprite's translucency
};

struct GS_OUT
{
    float4 posH         : SV_POSITION;
    float2 tex          : TEXCOORD;
    float  translucency : TRANSLUCENCY;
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

    const float2 texC[4] =
    {
        float2(1,0),
        float2(1,1),
        float2(0,0),
        float2(0,1)
    };

    float2 pos;
    pos.x = -(gWindowWidth  * 0.5f) + gin[0].pos.x;   // sprite's left edge pos
    pos.y = +(gWindowHeight * 0.5f) - gin[0].pos.y;   // sprite's top edge pos

    // left, right, top, bottom
    const float l = pos.x;
    const float r = l + gin[0].size.x;
    const float t = pos.y;
    const float b = t - gin[0].size.y;


    /*
        2D screen coordinates:

         *------- +Y --------*
         |                   |
        -x        0,0       +x
         |                   |
         *------- -Y --------*
    */

    float4 v[4];
    v[0] = float4(r, t, 0, 1);
    v[1] = float4(r, b, 0, 1);
    v[2] = float4(l, t, 0, 1);
    v[3] = float4(l, b, 0, 1);

    GS_OUT gout;
    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        gout.posH         = mul(v[i], gWorldViewOrtho);
        gout.tex          = texC[i];
        gout.translucency = gin[0].translucency;

        triStream.Append(gout);
    }
}
