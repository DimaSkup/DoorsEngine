#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_rare_changed.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_weather.hlsli"

#include "helpers/light.hlsli"
#include "helpers/noise_rand.hlsli"
#include "helpers/fog.hlsli"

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
    matrix world        : WORLD;
    
    float3 posW         : POSITION;
    float4 matAmbient   : MAT_AMBIENT;
    float4 matDiffuse   : MAT_DIFFUSE;
    float2 blend_dist   : TEXCOORD0;    // x = blend_factor btw two billboards, y = distance btw camera and vertex
    float4 fog          : TEXCOORD1;    // xyz = fog_color, w = fog_lerp_factor
    float4 tex          : TEXCOORD2;    // xy = tex for 1st billboard, zw = tex for 2nd billboard
    float4 projTex      : TEXCOORD3;    // coordinate onto shadow map
        
    uint   SampleId     : SV_SampleIndex;
};

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_IN pin) : SV_TARGET
{
    float2 scrSize = float2(gWindowWidth, gWindowHeight);

    const float f = rand(pin.posH.xy * rcp(scrSize) + (pin.SampleId * 37.45128));
    
    // a distance to the eye from this surface point
    const float distToEye = pin.blend_dist.y;
    
    // distance where billboard fades in and fades out
    static const float2 fadeRange = float2(40, 50);
    
    // billboard fade in
    if (distToEye < fadeRange.y)
    {
        if ((1.0 - f) > ((distToEye - fadeRange.x) * rcp(fadeRange.y - fadeRange.x)))
            discard;
    }
    
    // dissolve blending
    const float blend = pin.blend_dist.x;
    
    float4 diffTex;
    float3 normalMap;
    
    if (f > blend)
    {
        diffTex = gTextures[1].Sample(gSamLinearWrap, pin.tex.xy);
        
        // execute alpha clipping
        clip(diffTex.a - 0.7f);
        
        normalMap = gTextures[6].Sample(gSamLinearWrap, pin.tex.xy).rgb;
    }
    else
    {
        diffTex = gTextures[1].Sample(gSamLinearWrap, pin.tex.zw);
        
        // execute alpha clipping
        clip(diffTex.a - 0.7f);
        
        normalMap = gTextures[6].Sample(gSamLinearWrap, pin.tex.zw).rgb;
    }
    

    // --------------------  NORMAL  --------------------
    	
    // normalize a vector from vertex to eye position
    const float3 toEye = gCamPosW - pin.posW;
    
    // extract normal vector from normal map
    const float3 normalL = 2.0 * normalMap - 1.0;
    
    float3 normal = normalize(mul(normalL, (float3x3)pin.world));

    if (dot(toEye, normal) < 0)
        normal = -normal;

    
    // --------------------  LIGHT   --------------------
	
    // only the first light (sun) casts a shadow
    float shadow = CalcShadowFactorLQ(gSamShadow, gShadowMap, pin.projTex);

    // start with a sum of zero
    float4 ambient = 0;
    float4 diffuse = 0;

    // sum the light contribution from each light source (ambient, diffuse, specular)
    float4 A, D;
    int i = 0;

    // sum the light contribution from each directional light source
    CalcDirLightAmbDiff(
        pin.matAmbient,
        pin.matDiffuse,
        gDirLights[0],
        normal,
        A, D);

    ambient += A;
    diffuse += D * shadow;

    // sum the light contribution from each point light source
    for (i = 0; i < gCurrNumPointLights; ++i)
    {
        CalcPointLightAmbDiff(
            pin.matAmbient,
            pin.matDiffuse,
            gPointLights[i],
            pin.posW,
            normal,
            A, D);

       ambient += A;
       diffuse += D;
    }

    // compute light from the flashlight
    if (gTurnOnFlashLight)
    {
        CalcSpotLightAmbDiff(
            pin.matAmbient,
            pin.matDiffuse,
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
            pin.matAmbient,
            pin.matDiffuse,
            gSpotLights[i],
            pin.posW,
            normal,
            A, D);

       ambient += A;
       diffuse += D;
    }
    

    // modulate with late add
    float4 litColor = diffTex * (ambient + diffuse);

    
    // ---------------------  FOG  ----------------------
    if (gFogEnabled)
    {
        // blend the fog color and the lit color
        litColor = lerp(litColor, float4(pin.fog.xyz, 1.0), pin.fog.w);
    }

    return saturate(litColor);
}
