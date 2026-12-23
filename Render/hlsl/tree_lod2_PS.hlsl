#include "helpers/light.hlsli"
#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_weather.hlsli"

//---------------------------
// GLOBALS
//---------------------------
Texture2D              gShadowMap     : register(t7);
Texture2D              gTextures[22]  : register(t100);
SamplerState           gSamLinearWrap : register(s3);
SamplerComparisonState gSamShadow     : register(s5);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_IN
{
    float4 posH         : SV_POSITION;
    float2 tex          : TEXCOORD0;
    float3 normal       : NORMAL;
    float4 matAmbient   : TEXCOORD1;
    float4 matDiffuse   : TEXCOORD2;
    float4 fog	        : TEXCOORD3;   // xyz = fog_color, w = fog_lerp_factor
    float4 projTex      : TEXCOORD4;   // coordinate onto shadow map
};

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_IN pin) : SV_TARGET
{
    const float4 diffTex = gTextures[1].Sample(gSamLinearWrap, pin.tex);
        
    // execute alpha clipping
    clip(diffTex.a - 0.6f);

    
    // --------------------  LIGHT   --------------------

    // only the first light (sun) casts a shadow
    float shadow = CalcShadowFactorLQ(gSamShadow, gShadowMap, pin.projTex);


    // sum the light contribution from each light source (ambient, diffuse, specular)
    float4 A, D;

    // sum the light contribution from each directional light source
    CalcDirLightAmbDiff(
        pin.matAmbient,
        pin.matDiffuse,
        gDirLights[0],
        pin.normal,
        A, D);

    // modulate with late add
    float4 litColor = diffTex * (A + D * shadow);

    
    // ---------------------  FOG  ----------------------
    if (gFogEnabled)
    {
        // blend the fog color and the lit color
        litColor = lerp(litColor, float4(pin.fog.xyz, 1.0), pin.fog.w);
    }

    return saturate(litColor);
}
