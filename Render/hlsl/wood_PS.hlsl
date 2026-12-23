//==================================================================================
// Filename:  wood_PS.hlsl
// Desc:      pixel shader for rendering a wood material
//==================================================================================
#include "helpers/light.hlsli"
#include "helpers/fog.hlsli"
#include "helpers/color.hlsli"

#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_rare_changed.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_weather.hlsli"

#include "types/ps_in_basic_inst.hlsli"


//---------------------------
// GLOBALS
//---------------------------
Texture2D              gShadowMap    : register(t7);
Texture2D              gTextures[22] : register(t100);

SamplerState           gBasicSampler : register(s0);
SamplerComparisonState gSamShadow    : register(s5);

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_IN pin) : SV_Target
{
    // only the first light (sun) casts a shadow
    float shadow = CalcShadowFactor(gSamShadow, gShadowMap, pin.projTex);

	const float3 fogColor   = GetFogColor();
    const float4 diffTex    = gTextures[1].Sample(gBasicSampler, pin.tex);
    const float3 normalMap  = gTextures[6].Sample(gBasicSampler, pin.tex).rgb;
    const float  specPower  = RGBtoBW(diffTex.rgb);

    // --------------------  NORMAL MAP  --------------------

    // normalize the normal vector after interpolation
    float3 normalW = normalize(pin.normalW);
    
    // compute the bumped normal in the world space
    float3 bumpedNormalW = NormalSampleToWorldSpace(normalMap, normalW, pin.tangentW);
	
	
    // --------------------  LIGHT   --------------------

    // a vector in the world space from vertex to eye pos
    float3 toEyeW = gCamPosW - pin.posW;

    // compute the distance to the eye from this surface point
    float distToEye = length(toEyeW);

    // normalize
    toEyeW *= rcp(distToEye);


    // start with a sum of zero
    float4 ambient = 0;
    float4 diffuse = 0;
    float4 spec    = 0;

    // sum the light contribution from each light source (ambient, diffuse, specular)
    float4 A, D, S;

    // sum the light contribution from each directional light source
    for (int i = 0; i < gCurrNumDirLights; ++i)
    {
        ComputeDirectionalLight(
            (Material)pin.material,
            gDirLights[i],
            bumpedNormalW,
            toEyeW,
            specPower,
            A, D, S);

        ambient += A;
        diffuse += (D * shadow);
        spec    += (S * shadow);
    }

    // sum the light contribution from each point light source
    for (i = 0; i < gCurrNumPointLights; ++i)
    {
        ComputePointLight(
            (Material)pin.material,
            gPointLights[i],
            pin.posW,
            bumpedNormalW,
            toEyeW,
            specPower,
            A, D, S);

        ambient += A;
        diffuse += D;
        spec += S;
    }


    // compute light from the flashlight
    if (gTurnOnFlashLight)
    {
        ComputeSpotLight(
            (Material)pin.material,
            gSpotLights[0],
            pin.posW,
            bumpedNormalW,
            toEyeW,
            specPower,
            A, D, S);

        ambient += A;
        diffuse += D;
        spec += S;
    }


    // sum the light contribution from each spot light source
    for (i = 1; i < gCurrNumSpotLights; ++i)
    {
        ComputeSpotLight(
            (Material)pin.material,
            gSpotLights[i],
            pin.posW,
            bumpedNormalW, 
            toEyeW,
            specPower,
            A, D, S);

        ambient += A;
        diffuse += D;
        spec += S;
    }

    // modulate with late add
    float4 litColor = diffTex * (ambient + diffuse) + spec;

    
    // ---------------------  FOG  ----------------------

    if (gFogEnabled)
    {
        float fogLerp = saturate((distToEye - gFogStart) * rcp(gFogRange));

        // blend the fog color and the lit color
        litColor = lerp(litColor, float4(fogColor, 1.0), fogLerp);
    }

    return saturate(litColor);
}
