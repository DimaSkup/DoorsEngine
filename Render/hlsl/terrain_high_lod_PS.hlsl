//==================================================================================
// Desc:  a pixel shader for terrain rendering
//==================================================================================
#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_rare_changed.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_weather.hlsli"
#include "const_buffers/cb_terrain_material.hlsli"

#include "helpers/light.hlsli"
#include "helpers/color.hlsli"
#include "helpers/fog.hlsli"


//---------------------------
// GLOBALS
//---------------------------
Texture2D              gShadowMap       : register(t7);
Texture2D              gTextures[22]    : register(t100);

SamplerState           gBasicSampler    : register(s0);
SamplerState           gSamLinearWrap   : register(s3);
SamplerComparisonState gSamShadow       : register(s5);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_IN
{
    float4 posH         : SV_POSITION;  // homogeneous position
    float4 fog          : COLOR;
    float3 posW         : POSITION;
    float2 tex          : TEXCOORD0;
    float3 normal       : NORMAL;
    float4 projTex      : TEXCOORD1;    // coordinate onto shadow map
};

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_IN pin) : SV_Target
{
    // -------------  SAMPLE TEXTURES  ------------------

    // only the first light (sun) casts a shadow
    float shadow = CalcShadowFactor(gSamShadow, gShadowMap, pin.projTex);
    
    // use for smooth transient of some effects (mainly normal mapping, detail mapping)
    float depthLerpFactor = saturate(pin.posH.z / pin.posH.w * 6);

    // how many times we scale textures
    const float scaleDetailMap  = 256.0;
    const float scaleMap2       = 128.0;
    const float scaleMap3       = 128.0;
    const float scaleMap4       = 256.0;

    // unpack texture coordinate
    const float2 uv = pin.tex;
    
#if 0
          float4 diffMap1 = gTextures[1].Sample(gBasicSampler, uv*128);
    const float4 diffMap2 = gTextures[2].Sample(gBasicSampler, uv * scaleMap2);
    const float4 diffMap3 = gTextures[3].Sample(gBasicSampler, uv * scaleMap3);
    const float4 diffMap4 = gTextures[4].Sample(gBasicSampler, uv * scaleMap4);      
#else
    float4 diffMap1 = MixTexture(gTextures[1], gBasicSampler, uv, 128);
    float4 diffMap2 = gTextures[2].Sample(gBasicSampler, uv * scaleMap2);
    float4 diffMap3 = gTextures[3].Sample(gBasicSampler, uv * scaleMap3);
    float4 diffMap4 = MixTexture(gTextures[4], gBasicSampler, uv, scaleMap4);   
#endif
    
    const float4 normalMap1 = gTextures[5].Sample(gBasicSampler, uv * scaleDetailMap);
    const float4 normalMap2 = gTextures[6].Sample(gBasicSampler, uv * scaleMap2);
    const float4 normalMap3 = gTextures[7].Sample(gBasicSampler, uv * scaleMap3);
    const float4 normalMap4 = gTextures[8].Sample(gBasicSampler, uv * scaleMap4);
    
    const float4 splatMap = gTextures[13].Sample(gSamLinearWrap, uv);
    float4 detailMap = gTextures[16].Sample(gBasicSampler, uv * scaleDetailMap);
    
    // to make detail map brighter 
    detailMap *= 2.0;
    
    // make more contrast
    detailMap = detailMap*detailMap;

    // farther from us the influence of detail map is less visible
    detailMap = lerp(float4(1,1,1,1), detailMap, depthLerpFactor); 
    
    // blend with detail map
    diffMap1 *= detailMap;
    diffMap2 *= detailMap;
    diffMap3 *= detailMap;
    
    // blend diffuse maps 
    const float4 pixelDiff1   = lerp(diffMap1,   diffMap2, splatMap.r);
    const float4 pixelDiff2   = lerp(pixelDiff1, diffMap3, splatMap.g);
    const float4 diffMap      = lerp(pixelDiff2, diffMap4, splatMap.b);
    
    // blend normal maps
    const float4 pixelNorm1   = lerp(normalMap1, normalMap2, splatMap.r);
    const float4 pixelNorm2   = lerp(pixelNorm1, normalMap3, splatMap.g);
    const float4 normalMap    = lerp(pixelNorm2, normalMap4, splatMap.b);

    // farther from us the spec strength become closer to 1.0 (so it doesn't do anything)
    float specStrength = lerp(1.0, RGBtoBW(diffMap.rgb), depthLerpFactor);
    

    // --------------------  NORMAL MAP   --------------------

    // normalize the normal vector after interpolation
    const float3 normalW = normalize(pin.normal);

    // compute the bumped normal in the world space
    const float4 tangent = float4(1,0,0,1);
    float3 normal  = NormalSampleToWorldSpace(normalMap.rgb, normalW, tangent);
    
    // farther from us - less impact of normal map
    normal = lerp(normalW, normal, depthLerpFactor);

    // bias toward vertical variation
    normal = normalize(normal * float3(1,1,1.3));
    
    
    // --------------------  LIGHTING  --------------------

    // a vector in the world space from vertex to eye pos
    float3 toEyeW = gCamPosW - pin.posW;

    // compute the distance to the eye from this surface point
    const float distToEye = length(toEyeW);

    // normalize
    toEyeW *= rcp(distToEye);


    Material mat;
    mat.ambient  = gMatAmbient;
    mat.diffuse  = gMatDiffuse;
    mat.specular = gMatSpecular;
    mat.reflect  = gMatReflect;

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
            mat,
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
        ComputeSpotLight(
            mat,
            gSpotLights[0],
            pin.posW,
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
            mat,
            gSpotLights[i],
            pin.posW,
            normal,
            toEyeW,
            specStrength,
            A, D, S);

        ambient += A;
        diffuse += D;
        spec += S;
    }

    // modulate with late add
    float4 color = diffMap * (ambient + diffuse) + spec;
    
    // more contrast
    color = pow(abs(color), 1.2);

    // brighten a bit
    color = saturate(color * 1.2);

    
    // ---------------------  FOG  ----------------------

    if (gFogEnabled)
    {
        // compute linear interpolation of the fog
        const float fogLerp = CalcFogLerp(distToEye);

        // blend using lerp the fog color and the final color
        return lerp(color, pin.fog, fogLerp);
    }

    return saturate(color);
}
