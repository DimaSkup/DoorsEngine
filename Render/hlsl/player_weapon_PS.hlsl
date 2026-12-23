//==================================================================================
// Desc:  a pixel shader which is used as default (texturing + lighting)
//==================================================================================
#include "helpers/light.hlsli"
#include "helpers/fog.hlsli"                        // to get the fog color
#include "helpers/color.hlsli"

#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_rare_changed.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_weather.hlsli"
#include "const_buffers/cb_material_colors.hlsli"


//---------------------------
// GLOBALS
//---------------------------
Texture2D               gShadowMap     : register(t7);
Texture2D               gTextures[22]  : register(t100);

SamplerState            gBasicSampler  : register(s0);
SamplerComparisonState  gSamShadow     : register(s5);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_IN
{
    float4 posH           : SV_POSITION;  // homogeneous position
    float4 posW_texU      : TEXCOORD0;    // xyz = posW, w = texU
    float4 normalW_texV   : TEXCOORD1;    // xyz = normalW, w = texV 
    float4 tangentW       : TANGENT;      // tangent in world
	float4 projTex        : TEXCOORD2;    // coordinate onto shadow map
};

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_IN pin) : SV_Target
{
	// only the first light (sun) casts a shadow
	float shadow = CalcShadowFactor(gSamShadow, gShadowMap, pin.projTex);

    const float2 uv          = float2(pin.posW_texU.w, pin.normalW_texV.w);
    const float4 diffMap     = gTextures[1].Sample(gBasicSampler, uv);
	const float specStrength = RGBtoBW(diffMap.rgb);

    
    // --------------------  NORMAL  --------------------

	const float3 posW = pin.posW_texU.xyz;
	
    // a vector in the world space from vertex to eye pos
    float3 toEyeW = normalize(gCamPosW - posW);

    // normalize the normal vector after interpolation
    const float3 normal = normalize(pin.normalW_texV.xyz);
    
    // --------------------  LIGHT   --------------------

    // start with a sum of zero
    float4 ambient = 0;
    float4 diffuse = 0;
    float4 spec    = 0;

    // sum the light contribution from each light source (ambient, diffuse, specular)
    float4 A, D, S;

    Material material;
	material.ambient  = gAmbient;
	material.diffuse  = gDiffuse;
	material.specular = gSpecular;
	material.reflect  = gReflect;

    // sum the light contribution from each directional light source
    for (int i = 0; i < gCurrNumDirLights; ++i)
    {
        ComputeDirectionalLight(
            material,
            gDirLights[i],
            normal,
            toEyeW,
            specStrength,
            A, D, S);

        ambient += A;
        diffuse += (D * shadow);
        spec    += (S * shadow);
    }

    // sum the light contribution from each point light source
    for (i = 0; i < gCurrNumPointLights; ++i)
    {
        //ComputePointLight(
        ComputePointLightBlinnPhong(
            material,
            gPointLights[i],
            posW,
            normal,
            toEyeW,
            specStrength,
            A, D, S);

        ambient += A;
        diffuse += D;
        spec += S;
    }


    // compute light from the flashlight
    if (gTurnOnFlashLight)
    {
        ComputeSpotLight(
            material,
            gSpotLights[0],
            posW,
            normal,
            toEyeW,
            specStrength,
            A, D, S);

        ambient += A;
        diffuse += D;
        spec += S;
    }


    // sum the light contribution from each spot light source
    for (i = 1; i < gCurrNumSpotLights; ++i)
    {
        ComputeSpotLight(
            material,
            gSpotLights[i],
            posW,
            normal, 
            toEyeW,
            specStrength,
            A, D, S);

        ambient += A;
        diffuse += D;
        spec += S;
    }

    // modulate with late add
    return saturate((diffMap * (ambient + diffuse)) + spec);
}
