//==================================================================================
// Filename:    depth_prepass_skinned_mesh.hlsl
// Description: 
// 
// Created:     27.04.2026 by DimaSkup
//==================================================================================
#include "const_buffers/cb_per_object.hlsli"
#include "const_buffers/cb_skinned.hlsli"
#include "const_buffers/cb_camera.hlsli"


//---------------------------
// TYPEDEFS
//---------------------------
struct VS_IN
{
    // data per vertex
    float3 posL     : POSITION;      // vertex position in local space
    float4 weights  : WEIGHTS;
    uint4  boneIds  : BONEINDICES;
};

struct VS_OUT
{
    float4 posH : SV_POSITION;    // homogeneous position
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
    const float4 posL = mul(float4(vin.posL, 1.0), boneTransform);
    
    // transform position to world and homogeneous clip space
    const float4 posW = mul(posL, gWorld);
    vout.posH = mul(posW, gViewProj);

    return vout;
}
