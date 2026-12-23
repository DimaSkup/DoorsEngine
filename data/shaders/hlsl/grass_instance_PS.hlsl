//==================================================================================
// Desc:  a pixel shader for grass rendering
//==================================================================================
#include "const_buffers/cb_weather.hlsli"


//--------------------------------
// GLOBALS
//--------------------------------
Texture2D    gTextures[22]    : register(t100);
SamplerState gBasicSampler    : register(s0);

//--------------------------------
// TYPEDEFS
//--------------------------------
struct PS_IN
{
	float4 posH    : SV_POSITION;
	float2 tex     : TEXCOORD;
	float4 light   : COLOR0;          // light color on this fragment
	float4 fog     : COLOR1;          // rgb = fog_color, a = fog_lerp_factor
	float4 normal  : NORMAL;
};

//--------------------------------
// PIXEL SHADER
//--------------------------------
float4 PS(PS_IN pin) : SV_TARGET
{
    const float4 texDiff = gTextures[1].Sample(gBasicSampler, pin.tex);
    
    // execute alpha clipping
    clip(texDiff.a - 0.6);
	
    // compute final contribution from light sources
	float4 color = saturate(texDiff * pin.light);
	

    // ------------------------------------------

    if (gFogEnabled)
    {		
        const float3 fogColor = pin.fog.rgb;
		const float  fogLerp  = pin.fog.a;
		
        // blend the fog color and the lit color
        color = lerp(color, float4(fogColor, 1.0), fogLerp);
    }

    return color;
}
