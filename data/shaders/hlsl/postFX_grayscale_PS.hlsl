//==================================================================================
// Desc:  a pixel shader for a grayscale post effect
//==================================================================================
#include "const_buffers/cb_post_fx2.hlsli"
#include "const_buffers/post_fx_params_enum.hlsli"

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
// PIXEL SHADER
//---------------------------
float4 PS(PS_IN pin) : SV_Target
{
    const float intensity = GetPostFxParam(POST_FX_PARAMS_GRAYSCALE_INTENSITY);
	
    const float4 color = gScreenTex.Sample(gSamLinearClamp, pin.tex);
	
	// standard luminance weights (perceptual)
	const float gray = dot(color.rgb, float3(0.299, 0.587, 0.114));
	
	// create a grayscale color
	const float3 grayscale = gray.xxx;
    
	// blend original with grayscale based on intensity
	float3 finalColor = lerp(color.rgb, grayscale, intensity);

    return saturate(float4(finalColor, 1.0));
}
