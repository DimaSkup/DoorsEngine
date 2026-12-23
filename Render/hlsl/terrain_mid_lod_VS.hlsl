//==================================================================================
// Desc:  a vertex shader for terrain rendering
//==================================================================================
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_per_frame.hlsli"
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
    float4   posH       : SV_POSITION;  // homogeneous position
    float3   posW       : POSITION;     // position in world
    float2   tex        : TEXCOORD0;
    float3   normalW    : NORMAL;       // normal in world
	float4   fogColor   : COLOR;
    float4   projTex    : TEXCOORD1;    // coordinate onto shadow map
};

//---------------------------
// VERTEX SHADER
//---------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;

	vout.fogColor = float4(GetFogColor(), 1.0);
	
    // terrain vertices are already in world space
    vout.posW = vin.posL;

    // transform to homogeneous clip space
    vout.posH = mul(float4(vout.posW, 1.0), gViewProj);

    // surface normal
    vout.normalW = vin.normalL;

    // texture coords
    vout.tex = vin.tex;

    // transform to light's projective space
    vout.projTex = mul(float4(vout.posW, 1.0), gShadowTransform);

    return vout;
}
