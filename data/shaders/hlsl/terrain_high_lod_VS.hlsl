//==================================================================================
// Desc:  a vertex shader for terrain rendering
//==================================================================================
#include "const_buffers/cb_camera.hlsli"
#include "helpers/fog.hlsli"


//---------------------------
// TYPEDEFS
//---------------------------
struct VS_IN
{
    // data per vertex
    float3   posL       : POSITION;     // vertex position in local space
    float2   tex        : TEXCOORD;
    float3   normalL    : NORMAL;       // vertex normal in local space
};

struct VS_OUT
{
    float4   posH         : SV_POSITION;  // homogeneous position
    float4   posW_texU    : TEXCOORD0;    // xyz = posW, w = texU
    float4   normalW_texV : TEXCOORD1;    // xyz = normalW, w = texV
	float4   fogColor     : COLOR0;
};

//---------------------------
// VERTEX SHADER
//---------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;
	
	vout.fogColor = float4(GetFogColor(), 1.0);

    // terrain's each vertex is already in world space
    vout.posW_texU.xyz = vin.posL;

    // transform to homogeneous clip space
    vout.posH = mul(float4(vin.posL, 1.0), gViewProj);

    // normal vector
    vout.normalW_texV.xyz = vin.normalL;

    // output vertex texture attributes for interpolation across triangle
	vout.posW_texU.w    = vin.tex.x;
	vout.normalW_texV.w = vin.tex.y;

    return vout;
}
