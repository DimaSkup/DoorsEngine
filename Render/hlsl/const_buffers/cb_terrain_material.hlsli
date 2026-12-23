//==================================================================================
// Filename:  cb_terrain_material.hlsli
// Desc:      a constant buffer for terrain's material colors
//==================================================================================
#ifndef CB_TERRAIN_MATERIAL_HLSLI
#define CB_TERRAIN_MATERIAL_HLSLI

cbuffer cbTerrain : register(b2)
{
    float4 gMatAmbient;
    float4 gMatDiffuse;
    float4 gMatSpecular;
    float4 gMatReflect;
};

#endif