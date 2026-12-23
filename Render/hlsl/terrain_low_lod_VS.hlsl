//==================================================================================
// Desc:  a vertex shader for terrain rendering
//==================================================================================
#include "const_buffers/cb_terrain_material.hlsli"
#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_weather.hlsli"

#include "helpers/fog.hlsli"
#include "helpers/light.hlsli"


//---------------------------
// GLOBALS
//---------------------------
Texture2D              gShadowMap     : register(t7);
Texture2D              gSplatMap      : register(t113);

SamplerState           gSamLinearWrap : register(s3);
SamplerComparisonState gSamShadow     : register(s5);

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
    float4 posH     : SV_POSITION;  // homogeneous position
    float3 posW     : POSITION;
    float2 tex      : TEXCOORD;
    float4 splatMap : COLOR0;
    float4 fog      : COLOR1;       // xyz = fog_color, w = fog_lerp_factor
    float4 light    : COLOR2;       // light intensity for this vertex
};

//---------------------------
// compute light contribution from light sources
//---------------------------
float4 CalcLight(float3 posW, float3 normal)
{
	// only the first light (sun) casts a shadow
	float4 projTex = mul(float4(posW, 1.0), gShadowTransform);
    float shadow = CalcShadowFactor(gSamShadow, gShadowMap, projTex);

	normal = normalize(normal);
	
	// sum the light contribution from the SUN (ambient, diffuse)
    float4 ambient = 0;
    float4 diffuse = 0;
	
	float4 A, D;

	CalcDirLightAmbDiff(
		gMatAmbient,
		gMatDiffuse,
		gDirLights[0],
		normal,
		A, D);
		
	ambient += A;
	diffuse += D * shadow;
		
	 // sum the light contribution from each point light source
    for (int i = 0; i < gCurrNumPointLights; ++i)
    {
        CalcPointLightAmbDiff(
            gMatAmbient,
			gMatDiffuse,
            gPointLights[i],
            posW,
            normal,
            A, D);

        ambient += A;
        diffuse += D;
    }
	
	return ambient + diffuse;
}

//---------------------------
// VERTEX SHADER
//---------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;

	vout.fog.xyz = GetFogColor();
	
	// sample splat map per vertex
	vout.splatMap = gSplatMap.SampleLevel(gSamLinearWrap, vin.tex, 1);
	
    // terrain vertices is already in world space
    vout.posW = vin.posL;

    // transform to homogeneous clip space
    vout.posH = mul(float4(vout.posW, 1.0), gViewProj);

    // texture coords
    vout.tex = vin.tex;

    // light intensity for this vertex
	vout.light = CalcLight(vin.posL, vin.normalL);

    // compute linear interpolation of the fog
    vout.fog.w = CalcFogLerp(length(gCamPosW - vin.posL));

    
    return vout;
}
