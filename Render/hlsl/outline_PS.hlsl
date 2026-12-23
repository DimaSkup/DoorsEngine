//==================================================================================
// Filename:    outline_PS.hlsl
// Desc:        a pixel shader for drawing outline around a model
// 
// Created:     09.10.2026 by DimaSkup
//==================================================================================

Texture2D               gTextures[22]  : register(t100);
SamplerState            gBasicSampler  : register(s0);

struct PS_IN
{
    float4 posH : SV_POSITION; // homogeneous position
	float2 tex : TEXCOORD;
};

float4 PS(PS_IN pin) : SV_TARGET
{
	const float4 diffTex = gTextures[1].Sample(gBasicSampler, pin.tex);
	
	// alpha test
	clip(diffTex.a - 0.1);

	//return diffTex;
    return float4(1.0, 136.0/255.0, 0.0, 1.0);
    //return float4(1, 1, 1, 1);
}
