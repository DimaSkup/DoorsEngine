//==================================================================================
// Filename:  cb_material_colors.hlsli
// Desc:      a constant buffer for material colors
//==================================================================================

cbuffer cbMaterialColors : register(b12)
{
    float4 gAmbient;
    float4 gDiffuse;
    float4 gSpecular;
    float4 gReflect;
};
