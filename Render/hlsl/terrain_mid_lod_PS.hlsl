//==================================================================================
// Desc:  a pixel shader for terrain rendering (for LOD1,LOD2,etc.)
//==================================================================================
#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_rare_changed.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_weather.hlsli"
#include "const_buffers/cb_terrain_material.hlsli"

#include "helpers/color.hlsli"
#include "helpers/light.hlsli"
#include "helpers/fog.hlsli"


//---------------------------
// GLOBALS
//---------------------------
Texture2D gShadowMap     : register(t7);
Texture2D gTextures[22]  : register(t100);

SamplerState           gBasicSampler  : register(s0);
SamplerState           gSamLinearWrap : register(s3);
SamplerComparisonState gSamShadow     : register(s5);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_IN
{
    float4   posH       : SV_POSITION;  // homogeneous position
    float3   posW       : POSITION;     // position in world
    float2   tex        : TEXCOORD0;
    float3   normalW    : NORMAL;       // normal in world
	float4   fogColor   : COLOR;
    float4   projTex    : TEXCOORD1;    // coordinate onto shadow map
};

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_IN pin) : SV_Target
{
    // -------------  SAMPLE TEXTURES  ------------------

    // how many times we scale the detail map
    static const float scaleDetailMap  = 256.0;
    static const float scaleMap2       = 128.0;
    static const float scaleMap3       = 128.0;
    static const float scaleMap4       = 256.0;


    // only the first light (sun) casts a shadow
    float shadow = CalcShadowFactorLQ(gSamShadow, gShadowMap, pin.projTex);

    const float2 uv = pin.tex;
    
#if 0
          float4 diffMap1 = gTextures[1].Sample(gBasicSampler, uv*128);
    const float4 diffMap2 = gTextures[2].Sample(gBasicSampler, uv * scaleMap2);
    const float4 diffMap3 = gTextures[3].Sample(gBasicSampler, uv * scaleMap3);
    const float4 diffMap4 = gTextures[4].Sample(gBasicSampler, uv * scaleMap4);      
#else
	      float4 diffMap1 = MixTexture(gTextures[1], gBasicSampler, uv, 128);
    const float4 diffMap2 = gTextures[2].Sample(gBasicSampler, uv * scaleMap2);
    const float4 diffMap3 = gTextures[3].Sample(gBasicSampler, uv * scaleMap3);
    const float4 diffMap4 = MixTexture(gTextures[4], gBasicSampler, uv, scaleMap4);   
#endif

	const float4 splatMap = gTextures[13].Sample(gSamLinearWrap, uv);

    // blend diffuse maps 
    const float4 pixelDiff1 = lerp(diffMap1,   diffMap2, splatMap.r);
    const float4 pixelDiff2 = lerp(pixelDiff1, diffMap3, splatMap.g);
    const float4 diffMap    = lerp(pixelDiff2, diffMap4, splatMap.b);

	const float specStrength = RGBtoBW(diffMap.rgb);

    
    // --------------------  LIGHTING  --------------------

    // normalize the normal vector after interpolation
    const float3 normal = normalize(pin.normalW);

	// a vector in the world space from vertex to eye pos
	float3 toEyeW = gCamPosW - pin.posW;

    // compute the distance to the eye from this surface point
    const float distToEye = length(toEyeW);

    toEyeW *= rcp(distToEye);

    
    // start with a sum of zero
    float4 ambient = 0;
    float4 diffuse = 0;
	float4 spec = 0;

    // sum the light contribution from each light source (ambient, diffuse, specular)
    float4 A, D, S;

    Material mat;
    mat.ambient  = gMatAmbient;
    mat.diffuse  = gMatDiffuse;
    mat.specular = gMatSpecular;


    // sum the light contribution from each directional light source
    for (int i = 0; i < gCurrNumDirLights; ++i)
    {
        CalcDirLightAmbDiff(
            gMatAmbient,
            gMatDiffuse,
            gDirLights[i],
            normal,
            A, D);

        ambient += A;
        diffuse += D * shadow;
    }

    // sum the light contribution from each point light source
    for (i = 0; i < gCurrNumPointLights; ++i)
    {
	  ComputePointLight(
            mat,
            gPointLights[i],
            pin.posW,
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
        CalcSpotLightAmbDiff(
            gMatAmbient,
            gMatDiffuse,
            gSpotLights[0],
            pin.posW,
            normal,
            A, D);

        ambient += A;
        diffuse += D;
    }

    // sum the light contribution from each spot light source
    for (i = 1; i < gCurrNumSpotLights; ++i)
    {
		CalcSpotLightAmbDiff(
            gMatAmbient,
            gMatDiffuse,
			gSpotLights[i],
			pin.posW,
			normal,
			A, D);

        ambient += A;
        diffuse += D;
    }


    // modulate with late add
    float4 color = diffMap * (ambient + diffuse) + spec;

    // more contrast
    color = pow(abs(color), 1.2);

    color = saturate(color * 1.2);

    
    // ---------------------  FOG  ----------------------
    if (gFogEnabled)
    {
        // blend using lerp the fog color and the final color
        return lerp(color, pin.fogColor, CalcFogLerp(distToEye));
    }

    return saturate(color);
}
