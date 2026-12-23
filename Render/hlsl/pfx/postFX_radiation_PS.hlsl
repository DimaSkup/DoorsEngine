//==================================================================================
// Desc:  a pixel shader for a RADIATION post effect
//==================================================================================
#include "const_buffers/cb_post_fx.hlsli"
#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_rare_changed.hlsli"
#include "const_buffers/post_fx_params_enum.hlsli"

#include "helpers/color.hlsli"
#include "helpers/noise_rand.hlsli"


//---------------------------
// GLOBALS
//---------------------------
Texture2D gScreenTex : register(t12);
SamplerState gSamLinearClamp : register(s2);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_IN
{
    float4 posH : SV_POSITION;
    float2 tex  : TEXCOORD;
};

//---------------------------
// amber radioactive grade
//---------------------------
float3 StalkerGrade(float3 color)
{
    float l = RGBtoBW(color);
    
    // base desaturation
    float3 gray = l.xxx;
    color = lerp(color, gray, 1.0 - GetPostFxParam(PFX_RADIATION_SATURATION));
    
    // amber-gree tint matrix
    float3 tinted;
    tinted.r = l * GetPostFxParam(PFX_RADIATION_COLOR_TINT_R);
    tinted.g = l * GetPostFxParam(PFX_RADIATION_COLOR_TINT_G);
    tinted.b = l * GetPostFxParam(PFX_RADIATION_COLOR_TINT_B);
    
    // blend tint with desaturated base
    color = lerp(color, tinted, GetPostFxParam(PFX_RADIATION_STRENGTH));
    
    // contrast (low-mid contrast, slightly washed)
    color = (color - 0.5) * GetPostFxParam(PFX_RADIATION_CONTRAST) + 0.5;
    
    // exposure
    color *= GetPostFxParam(PFX_RADIATION_EXPOSURE);
    
    return color;
}

//---------------------------
// simple fog wash (distance fog fake using scree-space bias)
//---------------------------
float3 ApplyFog(float3 color, float2 uv)
{
    float fog = GetPostFxParam(PFX_RADIATION_FOG_AMOUNT);
    
    // pseudo depth feel: darker edges, washed center
    float2 d = uv * 2.0 - 1.0;
    float vignette = saturate(1.0 - dot(d, d));
    
    float3 fogFactor = lerp(1.0, vignette, fog);
    
    float3 fogColor = float3(0.55, 0.50, 0.35);
    
    return lerp(fogColor, color, fogFactor);
}

//---------------------------
// film grain
//---------------------------
float3 ApplyGrain(float3 color, float2 uv)
{
	float2 resolution = float2(gWindowWidth, gWindowHeight);

    float2 grainUV = floor(uv * resolution / GetPostFxParam(PFX_RADIATION_GRAIN_SCALE));
	
	float grain1 = rand(grainUV + gTime * 0.15);
	float grain2 = rand(grainUV * 0.5 + gTime * 0.05);

	float grain = lerp(grain1, grain2, 0.5);
	
	// compress contrast
	grain = (grain - 0.5) * 0.3;

    return color + grain.xxx * GetPostFxParam(PFX_RADIATION_GRAIN_STRENGTH);
}

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_IN pin) : SV_Target
{
    float3 color = gScreenTex.Sample(gSamLinearClamp, pin.tex).rgb;
    
    color = StalkerGrade(color);
    
    color = ApplyFog(color, pin.tex);
    
    color = ApplyGrain(color, pin.tex);
    
    color = saturate(color);
    
    return float4(color, 1.0);
}
