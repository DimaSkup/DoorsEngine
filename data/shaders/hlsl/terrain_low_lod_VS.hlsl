//==================================================================================
// Desc:  a vertex shader for terrain rendering
//==================================================================================
#include "const_buffers/cb_camera.hlsli"
#include "helpers/fog.hlsli"


//---------------------------
// GLOBALS
//---------------------------
Texture2D    gSplatMap      : register(t113);
SamplerState gSamLinearWrap : register(s3);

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
    float    texU       : TEXCOORD0;
    float3   normalW    : NORMAL;       // normal in world
    float    texV       : TEXCOORD1;
	float4   splatMap   : COLOR0;
	float4   fogColor   : COLOR1;
};

//---------------------------
// VERTEX SHADER
//---------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;

	vout.fogColor = float4(GetFogColor(), 1.0);
	
	// sample splat map per vertex
	vout.splatMap = gSplatMap.SampleLevel(gSamLinearWrap, vin.tex, 2);
	
    // transform pos from local to world space
    vout.posW = vin.posL;

    // transform to homogeneous clip space
    vout.posH = mul(float4(vout.posW, 1.0), gViewProj);

    // interpolating normal
    vout.normalW = vin.normalL;

    // output vertex texture attributes for interpolation across triangle
    vout.texU = vin.tex.x;
    vout.texV = vin.tex.y;


    return vout;
}
