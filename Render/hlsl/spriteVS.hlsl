//==================================================================================
// Desc:  a vertex shader for 2D sprites rendering
//==================================================================================
#include "const_buffers/cb_sprite.hlsli"
#include "const_buffers/cb_rare_changed.hlsli"

//---------------------------
// TYPEDEFS
//---------------------------
struct VS_OUT
{
    float2 pos          : POSITION;
    float2 size         : SIZE;
    float  translucency : TRANSLUCENCY;
};

//---------------------------
// VERTEX SHADER
//---------------------------
VS_OUT VS(uint id : SV_VertexID)
{
    VS_OUT vout;

    vout.pos.x          = gSpriteLeft;
    vout.pos.y          = gSpriteTop;
    vout.size.x         = gSpriteWidth;
    vout.size.y         = gSpriteHeight;
    vout.translucency   = gSpriteTranslucency;

    return vout;
}
