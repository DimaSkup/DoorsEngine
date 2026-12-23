//==================================================================================
// Filename:    debug_model_VS.hlsl
// Description: this is a vertex shader for debugging
// 
// Created:     24.11.24
//==================================================================================
#include "const_buffers/cb_per_object.hlsli"
#include "const_buffers/cb_skinned.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_per_frame.hlsli"


//---------------------------
// TYPEDEFS
//---------------------------
struct VS_IN
{
    // data per vertex
    float3 posL             : POSITION;     // vertex position in local space
    float2 tex              : TEXCOORD;
    float3 normalL          : NORMAL;       // vertex normal in local space
    float4 tangentL         : TANGENT;      // tangent in local space
    float4 weights          : WEIGHTS;
    uint4  boneIds          : BONEINDICES;
};

struct VS_OUT
{
    float4 posH           : SV_POSITION;  // homogeneous position
    float4 posW_texU      : TEXCOORD0;    // xyz = posW, w = texU
    float4 normalW_texV   : TEXCOORD1;    // xyz = normalW, w = texV 
    float4 tangentW       : TANGENT;      // tangent in world
	float4 projTex        : TEXCOORD2;    // coordinate onto shadow map
};

//---------------------------
//---------------------------
cbuffer cbDebug : register(b8)
{
	uint gCurrBoneId;
};

//---------------------------
// VERTEX SHADER
//---------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;

    const matrix boneTransform = 
		gBoneTransforms[vin.boneIds.x] * vin.weights.x +
        gBoneTransforms[vin.boneIds.y] * vin.weights.y +
		gBoneTransforms[vin.boneIds.z] * vin.weights.z +
		gBoneTransforms[vin.boneIds.w] * vin.weights.w;
	
	// assume no nonuniform scaling when transforming normals, so
	// that we don't have to use the inverse-transpose	
	const float4 posL  = mul(float4(vin.posL, 1.0), boneTransform);
	const float3 normL = mul(vin.normalL,           (float3x3)boneTransform);
	const float3 tangL = mul(vin.tangentL.xyz,      (float3x3)boneTransform); 
	
	
    // transform to world space
    const float4 posW = mul(posL, gWorld);
	
	vout.posW_texU = posW;
	
	// transform to homogeneous clip space
    vout.posH = mul(posW, gViewProj);

    // transform normal and tangent to world space
    vout.normalW_texV.xyz = mul(normL, (float3x3)gWorld);
    vout.tangentW.xyz     = mul(tangL, (float3x3)gWorld);
	
	// pass tangent handedness
	vout.tangentW.w = vin.tangentL.w;

	// texture coords
    vout.posW_texU.w    = vin.tex.x;
    vout.normalW_texV.w = vin.tex.y;
	
	// transform to light's projective space
	vout.projTex = mul(posW, gShadowTransform);

    return vout;
}
